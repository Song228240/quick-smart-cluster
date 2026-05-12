# i.MX（Qt）MQTT 遥测接入说明

本文描述 QuickSmartCluster 在 **i.MX6ULL + Linux** 上如何把 **CAN 状态、车速、高德坐标** 经 **MQTT** 发到 Broker，并与 [MQTT_Broker_WebAccess_Setup.md](./MQTT_Broker_WebAccess_Setup.md) 中的服务联调。

**相关源码**

- 遥测与发布：[`interfaces/vehicletelemetrymqtt.h`](../interfaces/vehicletelemetrymqtt.h)、[`interfaces/vehicletelemetrymqtt.cpp`](../interfaces/vehicletelemetrymqtt.cpp)
- CAN ID：`QSC_CAN_ID_AIRBAG`（`0x103`）见 [`interfaces/canbusmanager.h`](../interfaces/canbusmanager.h)
- 载荷解析：[`interfaces/canprotocol.h`](../interfaces/canprotocol.h)
- 组装与 CAN 回调：[`main.cpp`](../main.cpp)

---

## 1. 编译依赖

1. **Qt MQTT 模块**：`QuickSmartCluster.pro` 使用 `qtHaveModule(mqtt)`：若系统/SDK 带有 MQTT，则定义 **`QSC_WITH_QT_MQTT`** 并链接 `Qt5Mqtt`；否则 **不链 MQTT**，`VehicleTelemetryMqtt::startIfEnabled()` 在 `QSC_ENABLE_MQTT=1` 时仅打印警告（便于无模块的 x86 开发机通过编译）。  
   - **交叉 SDK**：需 sysroot 中带有 `qt_lib_mqtt`（与你 IMX Makefile 一致）。  
   - **桌面**：`sudo apt install libqt5mqtt5 qtdeclarative5-dev` 等（包名因发行版而异）。

2. **若缺模块**：可改用 Eclipse Paho C（需在工程中自行封装，作 Plan B，本文不展开）。

---

## 2. 启用方式（环境变量）

| 变量 | 默认值 | 说明 |
|------|--------|------|
| `QSC_ENABLE_MQTT` | `0` | 设 **`1`** 才连接 Broker；未启用时不创建外连，避免桌面上误发。 |
| `QSC_MQTT_HOST` | **空则 `broker.hivemq.com`** | 未设置时使用 **HiveMQ 免费公网测试 Broker**（1883，免账号，仅建议做功能验证；**无隐私保障**）。自建/局域网请设为 `127.0.0.1` 或你的服务器 IP。 |
| `QSC_MQTT_PORT` | `1883` | MQTT 明文端口。 |
| `QSC_MQTT_TOPIC_PREFIX` | `vehicle/qsc` | Topic 前缀，见 **§3**。 |
| `QSC_MQTT_VEHICLE_ID` | `imx6ull` | 同一前缀下区分多车；使用 **公网默认 Broker 时强烈建议改成唯一字符串**（如 `imx6ull_songcan_01`），避免与别人默认 Topic 撞车。 |
| `QSC_MQTT_USER` / `QSC_MQTT_PASSWORD` | 空 | Mosquitto 启用账号密码时填写。 |
| `QSC_STM32_CAN_TIMEOUT_MS` | `400` | 多久内未收到 **`0x200` 或 `0x201`** 任一帧，则认 **STM32 侧链路异常**。 |
| `QSC_TELEMETRY_INTERVAL_MS` | `5000` | 周期快照间隔。 |

---

## 3. Topic 约定

| Topic | 方向 | QoS | 说明 |
|-------|------|-----|------|
| `{prefix}/{vehicle}/telemetry/snapshot` | IMX → Broker | 0 或 1 | **每 5 s**（可配置）一条 JSON 周期快照 |
| `{prefix}/{vehicle}/events` | IMX → Broker | 1 | **事件**：气囊模拟 **0→1**、STM32 **踏板超时** |

示例：默认前缀 + 默认车 ID →  
`vehicle/qsc/imx6ull/telemetry/snapshot`

---

## 4. JSON 字段（周期快照）

| 字段 | 类型 | 来源 |
|------|------|------|
| `ts_ms` | int64 | `QDateTime::currentMSecsSinceEpoch()` |
| `latitude` / `longitude` | double | `AmapLocationWeatherClient`（GCJ-02，与高德一致） |
| `gps_valid` | bool | 与天安门 **演示默认坐标** 重合时置 `false`，否则 `true`（提示：接入真实 GNSS 后应改逻辑）。 |
| `speed_kmh` | int | `SpeedManager::currentSpeed()` |
| `airbag_deployed` | bool | CAN `0x103` 曾收到 `state=1`（锁存） |
| `stm32_can_ok` | bool | 在超时窗口内收到过 **`0x200`/`0x201`** 且 SocketCAN 连接 |
| `can_socket_connected` | bool | `CanBusManager::connected` |

---

## 5. 事件 JSON（`events`）

- **气囊（模拟）**  
  `{"type":"airbag_deploy_sim","ts_ms":...}`  
  在 **`state` 从假变真** 时立刻发送（不等待 5 s）。

- **STM32 踏板心跳丢失**  
  `{"type":"stm32_can_timeout","ts_ms":...}`  
  在 **链路由正常 → 异常** 时发送一次；恢复后再次丢失可再发（节流逻辑见源码注释）。

---

## 6. CAN 与 MQTT 的衔接要点

1. **踏板即心跳**：STM32 每 ~50 ms 发 `0x200`+`0x201`，IMX 收到任一类即刷新「最后见到 STM32 的时间戳」。  
2. **`0x103` 气囊**：与转向灯相同 **4 字节事件布局**；`QMain` 在 `frameReceived` 里 `case QSC_CAN_ID_AIRBAG` 交给 `VehicleTelemetryMqtt`。  
3. **CAN 未开**：若未设 `QSC_ENABLE_CAN=1`，则无踏板心跳，`stm32_can_ok` 将为假（符合预期）。

---

## 7. 运行示例

### 7.1 最快试通（公网 HiveMQ，无需自建 Broker）

在本机已编译进 **Qt MQTT** 的前提下：

```bash
export QSC_ENABLE_MQTT=1
# 可不设 QSC_MQTT_HOST，程序默认 broker.hivemq.com
export QSC_MQTT_VEHICLE_ID=my_car_unique_id
./QuickSmartCluster
```

另开终端用 `mosquitto_sub -h broker.hivemq.com -p 1883 -t 'vehicle/qsc/my_car_unique_id/#' -v`（或 MQTTX 桌面版）订阅即可看到上报。**勿把敏感数据发到公网测试机。**

### 7.2 局域网自建 Mosquitto

1. PC 上按 [MQTT_Broker_WebAccess_Setup.md](./MQTT_Broker_WebAccess_Setup.md) 启动 Mosquitto。  
2. 板端：

```bash
export QSC_ENABLE_CAN=1
export QSC_ENABLE_MQTT=1
export QSC_MQTT_HOST=192.168.1.100   # 填你 PC 的 IP
/opt/QuickSmartCluster/bin/QuickSmartCluster
```

3. PC 上 `mosquitto_sub -h localhost -t 'vehicle/qsc/#' -v` 观察输出。

---

## 8. 版本记录

| 版本 | 日期 | 说明 |
|------|------|------|
| 1.0 | 2026-05-04 | 初版：`VehicleTelemetryMqtt`、Topic、JSON、环境变量 |
| 1.1 | 2026-05-04 | 未设置 `QSC_MQTT_HOST` 时默认 **`broker.hivemq.com`**（公网试通；自备 Broker 时显式写 IP/localhost） |
