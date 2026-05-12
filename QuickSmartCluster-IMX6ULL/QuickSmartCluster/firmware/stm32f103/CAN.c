#include "CAN.h"

/*
 * @brief: 内部函数，初始化 GPIO：PA12 为 CAN_TX（复用推挽），PA11 为 CAN_RX（上拉输入）
 * @param: 无
 * @retval: 无
 * @note: 时钟来自 RCC_APB2Periph_GPIOA；引脚与 STM32F103 数据手册 CAN 复用功能一致
 */
static void CAN_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 开启 GPIOA 时钟 (APB2) */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    /* PA12: CAN_TX，复用推挽输出 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* PA11: CAN_RX，上拉输入模式 */
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
}

/*
 * @brief: 内部函数，配置 CAN1 波特率与工作模式（LoopBack 或 Normal）
 * @param: mode — CAN_Mode_LoopBack 或 CAN_Mode_Normal，来自 ST 库枚举
 * @retval: 无
 * @note: APB1=36MHz 时 Prescaler=48、BS1=2tq、BS2=3tq → 125 kbps（与 IMX6ULL 端 Qt 配置一致便于联调）
 */
static void CAN_Config(uint32_t mode)
{
    CAN_InitTypeDef CAN_InitStructure;

    /* 开启 CAN1 时钟 (APB1) */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_CAN1, ENABLE);

    /* CAN 初始化配置，波特率 125k @ 典型 36MHz CAN 时钟 */
    CAN_InitStructure.CAN_ABOM = DISABLE;        /* 自动总线关闭管理 */
    CAN_InitStructure.CAN_AWUM = DISABLE;        /* 自动唤醒 */
    CAN_InitStructure.CAN_Prescaler = 48;        /* 波特率分频 */
    CAN_InitStructure.CAN_BS1 = CAN_BS1_2tq;     /* 时间段1 */
    CAN_InitStructure.CAN_BS2 = CAN_BS2_3tq;     /* 时间段2 */
    CAN_InitStructure.CAN_SJW = CAN_SJW_2tq;     /* 同步跳转宽度 */
    CAN_InitStructure.CAN_Mode = mode;           /* LoopBack 或 Normal */
    CAN_InitStructure.CAN_NART = DISABLE;        /* 自动重传 */
    CAN_InitStructure.CAN_RFLM = DISABLE;        /* FIFO 锁定 */
    CAN_InitStructure.CAN_TTCM = DISABLE;        /* 时间触发通信 */
    CAN_InitStructure.CAN_TXFP = DISABLE;        /* 发送优先级 */

    CAN_Init(CAN1, &CAN_InitStructure);
}

/*
 * @brief: 内部函数，配置过滤器为「全通过」掩码模式，匹配结果进入 FIFO0
 * @param: 无
 * @retval: 无
 * @note: 掩码全 0 表示不屏蔽位，便于开发与 Linux SocketCAN 对端任意 ID 联调
 */
static void CAN_Filter_Init(void)
{
    CAN_FilterInitTypeDef CAN_FilterInitStructure;

    /* 过滤器 0，32bit 掩码模式，全部通过 */
    CAN_FilterInitStructure.CAN_FilterNumber = 0;
    CAN_FilterInitStructure.CAN_FilterActivation = ENABLE;
    CAN_FilterInitStructure.CAN_FilterFIFOAssignment = CAN_FilterFIFO0;  /* 输出到 FIFO0 */
    CAN_FilterInitStructure.CAN_FilterIdHigh = 0x0000;
    CAN_FilterInitStructure.CAN_FilterIdLow = 0x0000;
    CAN_FilterInitStructure.CAN_FilterMaskIdHigh = 0x0000;  /* 掩码全0 = 全部通过 */
    CAN_FilterInitStructure.CAN_FilterMaskIdLow = 0x0000;
    CAN_FilterInitStructure.CAN_FilterMode = CAN_FilterMode_IdMask;
    CAN_FilterInitStructure.CAN_FilterScale = CAN_FilterScale_32bit;

    CAN_FilterInit(&CAN_FilterInitStructure);
}

/*
 * @brief: 初始化 CAN1 为 Loopback 模式（供 CAN_LoopbackTest 或离线自检）
 * @param: 无
 * @retval: 无
 */
void CAN_Init_Loopback(void)
{
    CAN_GPIO_Init();
    CAN_Config(CAN_Mode_LoopBack);
    CAN_Filter_Init();
}

/*
 * @brief: 初始化 CAN1 为 Normal 模式（实际总线）
 * @param: 无
 * @retval: 无
 */
void CAN_Init_Normal(void)
{
    CAN_GPIO_Init();
    CAN_Config(CAN_Mode_Normal);
    CAN_Filter_Init();
}

/*
 * @brief: 发送标准帧数据到 CAN1
 * @param: id — 11 位标准 ID；len — DLC；data — 载荷指针
 * @retval: 0 成功；1 邮箱满或等待发送完成超时
 */
uint8_t CAN_TransmitData(uint32_t id, uint8_t len, uint8_t *data)
{
    CanTxMsg txMsg;
    uint8_t mailbox;
    uint32_t timeout = 0;

    if (len > 8) {
        len = 8;  /* CAN 最大 8 字节 */
    }

    txMsg.StdId = id & 0x7FF;  /* 11bit 标准 ID */
    txMsg.ExtId = 0;
    txMsg.IDE = CAN_Id_Standard;  /* 标准 ID */
    txMsg.RTR = CAN_RTR_Data;       /* 数据帧 */
    txMsg.DLC = len;

    for (uint8_t i = 0; i < len; i++) {
        txMsg.Data[i] = data[i];
    }

    /* 请求发送 */
    mailbox = CAN_Transmit(CAN1, &txMsg);
    if (mailbox == CAN_TxStatus_NoMailBox) {
        return 1;  /* 发送邮箱满 */
    }

    /* 等待发送完成 */
    while (CAN_TransmitStatus(CAN1, mailbox) != CAN_TxStatus_Ok) {
        timeout++;
        if (timeout > 100000) {
            return 1;  /* 超时 */
        }
    }

    return 0;
}

/*
 * @brief: 查询 FIFO0 是否挂有接收帧
 * @param: 无
 * @retval: 1 有；0 无
 */
uint8_t CAN_HasPendingMessage(void)
{
    return (CAN_MessagePending(CAN1, CAN_FIFO0) > 0) ? 1 : 0;
}

/*
 * @brief: 从 FIFO0 读出一帧
 * @param: id/len/data — 输出参数，data 至少 8 字节
 * @retval: 0 成功；1 FIFO 空
 */
uint8_t CAN_ReceiveData(uint32_t *id, uint8_t *len, uint8_t *data)
{
    CanRxMsg rxMsg;

    if (CAN_MessagePending(CAN1, CAN_FIFO0) == 0) {
        return 1;  /* 无消息 */
    }

    CAN_Receive(CAN1, CAN_FIFO0, &rxMsg);

    /* 获取 ID */
    if (rxMsg.IDE == CAN_Id_Standard) {
        *id = rxMsg.StdId;
    } else {
        *id = rxMsg.ExtId;
    }

    /* 获取数据 */
    if (rxMsg.RTR == CAN_RTR_Data) {
        *len = rxMsg.DLC;
        for (uint8_t i = 0; i < rxMsg.DLC; i++) {
            data[i] = rxMsg.Data[i];
        }
    } else {
        *len = 0;  /* 远程帧无数据 */
    }

    return 0;
}

/*
 * @brief: 在 Loopback 已初始化前提下，发送固定测试帧并比对接收
 * @param: 无
 * @retval: 1 通过；0 失败
 */
uint8_t CAN_LoopbackTest(void)
{
    uint8_t txData[8] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88};
    uint8_t rxData[8] = {0};
    uint32_t rxId = 0;
    uint8_t rxLen = 0;
    uint32_t timeout = 0;

    /* 发送测试帧 */
    if (CAN_TransmitData(0x7FF, 8, txData) != 0) {
        return 0;  /* 发送失败 */
    }

    /* 等待接收，带超时 */
    while (!CAN_HasPendingMessage()) {
        timeout++;
        if (timeout > 100000) {
            return 0;  /* 超时未收到 */
        }
    }

    /* 接收 */
    if (CAN_ReceiveData(&rxId, &rxLen, rxData) != 0) {
        return 0;
    }

    /* 验证数据 */
    if (rxId != 0x7FF || rxLen != 8) {
        return 0;
    }
    for (uint8_t i = 0; i < 8; i++) {
        if (rxData[i] != txData[i]) {
            return 0;
        }
    }

    return 1;  /* 自检通过 */
}
