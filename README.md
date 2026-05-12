# Quick Smart Cluster（智能汽车仪表盘）

本仓库是一套面向车载场景的 **车身控制端 + 仪表盘（上位机）** 联合工程：下位机采集开关与踏板等信号并通过 **CAN 总线** 上报，上位机在 **NXP i.MX6ULL** 上运行 **Qt** 界面进行显示与业务逻辑处理。

---

## 1. 硬件与软件概况

| 模块 | 说明 |
|------|------|
| **车身控制端（下位机）** | MCU：**STM32F103C8T6**。工程目录：`QuickSmartCluster-STM32/` |
| **仪表盘（上位机）** | 平台：**i.MX6ULL**。Qt 应用工程：`QuickSmartCluster-IMX6ULL/QuickSmartCluster/` |
| **Qt 版本** | **5.12.8 LTS**（请在构建与部署环境中使用该版本或与之兼容的运行库，以保证行为一致） |
| **仪表盘软件架构** | **Qt Quick（QML）** 与 **Qt C++** 联合开发：界面与动画主要在 QML，总线、业务类等逻辑在 C++ 中实现并向 QML 暴露 |

---

## 2. 上下位机通信：CAN

- **物理与协议**：上下位机之间采用 **CAN（经典 CAN，标准帧）** 互联，与工程中协议说明一致。
- **波特率**：**125 kbps（125000 bit/s）**  
  - 下位机在 `QuickSmartCluster-STM32/Hardware/CAN.c`（及 IMX 工程内参考固件 `QuickSmartCluster-IMX6ULL/QuickSmartCluster/firmware/stm32f103/CAN.c`）中配置：`CAN_Prescaler = 48`，`CAN_BS1 = CAN_BS1_2tq`（位段 1 为 **2** 个时间量子），`CAN_BS2 = CAN_BS2_3tq`（位段 2 为 **3** 个时间量子）。每位包含同步段 **1 TQ**，故每位总长度 **1 + 2 + 3 = 6 TQ**。  
  - STM32F103 的 CAN 时钟来自 **APB1**。常见配置为系统时钟 **72 MHz**、APB1 预分频为 **2**，则 **APB1 = 36 MHz**，CAN 位速率满足：

    **`波特率 = f_CAN_CLK / (Prescaler × (1 + BS1_TQ + BS2_TQ))`**

    代入 **`f_CAN_CLK = 36 MHz`**、**`Prescaler = 48`**、**`1 + BS1 + BS2 = 1 + 2 + 3 = 6`**：

    **`36 000 000 / (48 × 6) = 125 000 b/s`** → **125 kbps**。

    若你修改了 RCC 导致 APB1/CAN 时钟不是 **36 MHz**，需按同一公式重新核算 **Prescaler / BS1 / BS2**，否则总线上波特率不一致会导致通信异常。

  - 上位机在 Linux 上通常通过 **SocketCAN** 使用 CAN，`QuickSmartCluster-IMX6ULL/QuickSmartCluster/interfaces/canbusmanager.cpp` 中注释约定系统侧例如：`ip link set can0 type can bitrate 125000`，与下位机 **125 kbps** 对齐。

更完整的帧 ID 与数据布局见：`QuickSmartCluster-IMX6ULL/QuickSmartCluster/docs/CAN_Protocol.md`。

---

## 3. 仓库目录导读（简要）

- **`QuickSmartCluster-STM32/`**：STM32F103 车身控制固件（CAN、GPIO、ADC 等）。
- **`QuickSmartCluster-IMX6ULL/QuickSmartCluster/`**：i.MX6ULL 侧 Qt 工程（含 QML 资源、`CanBusManager` 等接口层及交叉编译脚本等）。

---

## 4. 构建提示（摘要）

- **上位机**：在目标 SDK（如 Yocto/Poky 提供的交叉工具链）下使用 Qt 5.12.8 对应环境编译 `QuickSmartCluster.pro`；具体可参考工程内脚本（例如 `scripts/cross_build_imx6ull.py`）与现有文档。
- **下位机**：使用 Keil / STM32CubeIDE 等导入 `QuickSmartCluster-STM32` 工程按惯例编译烧录即可（以你本地工程配置为准）。

如有环境与路径差异，请以实际工具链与板级文档为准，并保持 **CAN 波特率 125 kbps** 在整条总线上一致。
