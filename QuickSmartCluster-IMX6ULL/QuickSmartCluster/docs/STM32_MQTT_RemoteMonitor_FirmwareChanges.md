# STM32 固件修改说明（MQTT 远程监控配套）

本文档汇总 **远程车身监控 / 气囊模拟 / CAN 心跳** 所需的 **STM32F103 侧全部修改要点**，便于你在 Keil/STM32CubeIDE 工程里逐条落地。  
（IMX 上位机与 MQTT 见 [IMX_MQTT_Telemetry_Integration.md](./IMX_MQTT_Telemetry_Integration.md)；CAN 载荷约定见 [CAN_Protocol.md](./CAN_Protocol.md)。）

---

## 1. 目标行为（与设计对齐）

| 功能 | 行为 |
|------|------|
| 气囊模拟 | 上电 **未弹开**；按下 **PA15** 一次后 **锁存为已弹开**，并通过 CAN 通知 IMX（载荷 `state=1`）。 |
| 链路心跳 | **不强制** 新增独立「心跳 ID」：`0x200` 刹车、`0x201` 油门已在 **每圈主循环**（约 50 ms）各发一帧，等价 **~20 Hz 周期证明 STM32 仍在发**。IMX 若在超时内收不到任一脚踏板帧，即认为 **与 STM32 的 CAN 通信异常**。 |
| 可选增强 | 若你仍希望单独序号心跳（例如仅诊断），可 **新增** 标准帧 `0x104`、DLC=4、`data[0..2]` 为 24 位计数器小端、`data[3]=0`（**可选附录**，当前 IMX 默认 **不解析** `0x104`）。 |

---

## 2. CAN 层修改（`Hardware/CAN.h` 等）

1. **新增宏**（与 IMX `QSC_CAN_ID_AIRBAG` 一致）：

   ```c
   #define CAN_ID_AIRBAG   0x103u   /* 气囊模拟（事件帧），与转向灯/双闪同一载荷布局 */
   ```

2. **载荷格式**：与转向灯 `SendCAN_Event` 完全一致（见 [CAN_Protocol.md](./CAN_Protocol.md) 第 3 节）：

   - `data[0]`：`0` = 未弹开，`1` = 已弹开（模拟）。
   - `data[1..2]`：小端 `value`，气囊场景固定 `0` 即可。
   - `data[3]`：`0`。

3. **发送时机**：在「从未弹开 → 已弹开」边沿发送 **`state=1`** 一帧即可；若 IMX 需冷启动同步，可在上电后补发一帧 **`state=0`**（可选）。

---

## 3. GPIO：安全气囊按钮（PA15）

### 3.1 引脚与初始状态

- **功能**：GPIO 数字输入，**内部上拉**，按下为低有效或高有效由你硬件接法决定；下文以 **按下为低（接地）** 为例。
- **初始**：气囊逻辑 **关闭**（未弹开）。

### 3.2 STM32F103 特殊注意：JTAG 与 PA15

在 STM32F103 上，**PA13/PA14/PA15 默认与 SWD/JTAG 调试复用**。若要把 **PA15 用作普通 GPIO**：

- 需在早期初始化里通过 **AFIO** 关闭 JTAG 或 **仅保留 SWD**（常用： `GPIO_PinRemapConfig(GPIO_Remap_SWJ_Disable, ENABLE)` 的变体 —— **务必查 ST 官方范例与你现有 `KEY_init()`**），否则可能出现 **PA15 读不到电平** 或 **下载器无法再连接**。
- **强烈建议**：改完 GPIO 映射后，先验证 **仍可通过 SWD 下载**，再焊线接按键。

若你暂时不想动 JTAG：**可改用其它空闲 GPIO**（如 PB12），并同步更新本文与原理图。

### 3.3 软件逻辑建议

1. **去抖**：检测到按下后延时 **20 ms** 再读一次，仍为按下则有效（与现有 `Handle_LeftTurn_Button` 一致）。
2. **锁存**：有效按下后，若当前 `s_airbagDeployed==0`，置 `1`，并调用  
   `SendCAN_Event(CAN_ID_AIRBAG, 1, 0);`  
   然后进入 **等待松开**（可选，避免长按重复触发）。
3. **可选复位**：若实验中需「重新演练」，可定义 **长按 3 s** 或 **第二颗按键** 将 `s_airbagDeployed` 清 0 并 `SendCAN_Event(CAN_ID_AIRBAG, 0, 0)`（按需实现）。

---

## 4. `User/main.c` 集成步骤

1. 增加静态变量，例如：`static uint8_t s_airbagDeployed = 0;`、`static uint8_t s_waitAirbag = 0;`。
2. 在 `System_Init()` 末尾或 `KEY_init` 扩展中完成 **PA15 输入 + 上拉** 与（若需要）**JTAG 释放**。
3. 实现 `Handle_Airbag_Button(void)`，参照 `Handle_LeftTurn_Button` 的等待松开状态机。
4. 在 `while(1)` 主循环中，在其它按键处理之后调用 `Handle_Airbag_Button();`。
5. 若 OLED 需提示，可在某行显示 `AIR:OK` / `AIR:ON` 等（可选）。

---

## 5. 心跳：是否还要单独发「心跳包」？

**默认不需要。** 现有逻辑 **每个主循环** 调用 `SendCAN_PedalSnapshot(CAN_ID_BRAKE, ...)` 与 `SendCAN_PedalSnapshot(CAN_ID_THROTTLE, ...)`，即 IMX 侧可仅凭 **`0x200` / `0x201` 是否超时** 判断 STM32 是否仍在这条 CAN 上正常发流。

若踩下踏板导致 level 长期不变，帧仍 **每 50 ms 重复发送**，心跳依然成立。

---

## 6. 真车会不会出现「车内部件通信失效」？

**会。** 典型原因包括：

- CAN 线束断线、接触不良、终端电阻不匹配；  
- 强电磁干扰导致错误帧增多、节点进入 **Bus-Off**；  
- 对端 ECU 复位或软件停发周期帧；  

量产车通常用 **网络管理 / 心跳 / DTC** 与冗余策略；本台架用 **踏板周期帧超时** 类比判断 **与 STM32 链路丢失**，便于联调远程告警。

---

## 7. 版本记录

| 版本 | 日期 | 说明 |
|------|------|------|
| 1.0 | 2026-05-04 | 初版：PA15 气囊、`0x103`、踏板作心跳、JTAG 注意 |
