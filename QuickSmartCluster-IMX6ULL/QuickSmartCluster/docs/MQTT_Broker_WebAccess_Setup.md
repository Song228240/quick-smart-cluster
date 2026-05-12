# MQTT Broker 搭建与浏览器访问数据

本文说明如何在 **开发机 / 局域网 NAS / 公网 VPS** 上运行 **Eclipse Mosquitto**，并让 **板端 i.MX（Qt）** 与 **浏览器** 访问同一条 Topic 上的数据。  
（Qt 侧配置见 [IMX_MQTT_Telemetry_Integration.md](./IMX_MQTT_Telemetry_Integration.md)。）

---

## 0. 零安装试通（公网测试 Broker）

若只想先验证程序能否上报，可使用 **HiveMQ 免费公网测试 Broker**：`broker.hivemq.com`，端口 **`1883`**。程序在 **未设置** 环境变量 `QSC_MQTT_HOST` 时默认连此地址（仍需 `QSC_ENABLE_MQTT=1` 且编译含 Qt MQTT）。

- 数据**不保证私密**，勿发真实隐私。  
- 自建/局域网调试时，请 **`export QSC_MQTT_HOST=127.0.0.1`** 或你的内网 IP。

---

## 1. 为什么浏览器不能「直接打开 1883」

- **`1883` 是 MQTT 二进制协议**，不是 HTTP 网页。  
- 要在 **网页里** 订阅消息，需要 Broker 开启 **MQTT over WebSocket**（常见端口 **9001**），再用 **MQTT.js** 或 **MQTTX Web** 连接 `ws://...` / `wss://...`。

---

## 2. 方案 A：本机 / 局域网 Docker Compose（推荐联调）

### 2.1 目录结构示例

在项目外任意目录（或本仓库 `docs/mqtt/` 旁自建）放置：

- `docker-compose.yml`
- `mosquitto/config/mosquitto.conf`
- `mosquitto/config/passwordfile.example`（仅示例，**勿提交真实密码**）

### 2.2 `mosquitto.conf` 示例（匿名仅限实验室；生产见 §5）

```conf
allow_anonymous true

listener 1883
protocol mqtt

listener 9001
protocol websockets

persistence true
persistence_location /mosquitto/data/
log_dest stdout
```

说明：

| 端口 | 用途 |
|------|------|
| 1883 | 传统 MQTT，**给板子 / Qt `QMqttClient` 用** |
| 9001 | WebSocket，**给浏览器测试页 / MQTTX Web 用** |

### 2.3 `docker-compose.yml` 示例

```yaml
services:
  mosquitto:
    image: eclipse-mosquitto:2
    ports:
      - "1883:1883"
      - "9001:9001"
    volumes:
      - ./mosquitto/config/mosquitto.conf:/mosquitto/config/mosquitto.conf:ro
      - mosquitto-data:/mosquitto/data
    restart: unless-stopped

volumes:
  mosquitto-data:
```

启动：

```bash
docker compose up -d
```

### 2.4 命令行验证（宿主机已安装 `mosquitto-clients`）

**订阅（终端 1）：**

```bash
mosquitto_sub -h 127.0.0.1 -p 1883 -t 'vehicle/#' -v
```

**发布（终端 2）：**

```bash
mosquitto_pub -h 127.0.0.1 -p 1883 -t 'vehicle/demo/telemetry/snapshot' -m '{"hello":1}'
```

若 `sub` 能收到，说明 Broker 正常。

---

## 3. 浏览器里看同一条 Topic

### 3.1 使用 MQTTX（桌面版或 Web）

1. 新建连接：**Host** = 你运行 Docker 的机器 IP（本机即 `127.0.0.1`）。  
2. **Port**：若用 WebSocket 客户端，填 **9001**，并选择 **ws://**（非 TLS）。  
3. **Path**：Mosquitto 2 默认 WebSocket 路径一般为 **`/`**（若连接失败，可查阅当前镜像文档；旧版有时为 `/mqtt`）。  
4. Subscribe：`vehicle/#` 或你在 Qt 里配置的 `QSC_MQTT_TOPIC_PREFIX`。

### 3.2 极简 HTML + MQTT.js（局域网）

将 `mqtt.min.js` 保存到本地（或 CDN），示例逻辑：

- `connect('ws://服务器IP:9001')`  
- `client.subscribe('vehicle/+/telemetry/snapshot')`  
- `client.on('message', ...)` 把 payload 填进 `<pre>`。

**注意：若为 HTTPS 页面，浏览器要求 `wss://`，需 §5 的 TLS。**

---

## 4. 可选：Node-RED 做网页仪表盘

在 `docker-compose.yml` 中增加 `nodered` 服务（官方镜像 `nodered/node-red`），映射端口例如 **1880**。  
浏览器访问 `http://IP:1880`，拖拽 **mqtt in** 节点指向 `192.168.x.x:1883`，再接 **debug** 或 **dashboard** 控件，即可不写前端代码查看曲线/文本。

---

## 5. 公网 VPS 与安全（简述）

1. **不要用 `allow_anonymous true` 暴露在公网。** 使用 `password_file` + `allow_anonymous false`。  
2. 防火墙仅开放 **1883/9001**（或你改动的端口），并对管理机 IP 限流。  
3. **WebSocket 对外建议 `wss://`**：前面加 **Nginx/Caddy** 终止 TLS，或 Mosquitto 原生 `capath` + `certfile` + `keyfile`。  
4. 仓库内只保留 **`mosquitto.conf.example`** 与 **占位密码**，真实 `passwordfile` 加入 `.gitignore`。

---

## 6. 与板子联网的 IP 配置

- 板子与 PC 在同一网段：Broker 填 **PC 的局域网 IP**。  
- 板子在远端：Broker 填 **VPS 公网 IP 或域名**，并开启 §5 的 **TLS + 认证**。

---

## 7. 版本记录

| 版本 | 日期 | 说明 |
|------|------|------|
| 1.0 | 2026-05-04 | 初版：Mosquitto Docker、1883/9001、浏览器与 Node-RED |
