/*
 * @brief: STM32F103 主程序示例：读取油门/刹车传感器（ADC），通过 CAN 发送给 i.MX6ULL
 * @note: 需要配合 CAN.c/CAN.h 使用，波特率 125kbps
 */

#include "stm32f10x.h"
#include "CAN.h"
#include <stdint.h>

/*
 * @brief: ADC 通道定义
 * @note: PA0=油门传感器, PA1=刹车传感器（根据实际硬件调整）
 */
#define ADC_CHANNEL_THROTTLE    0   /* ADC1_IN0 -> PA0 */
#define ADC_CHANNEL_BRAKE       1   /* ADC1_IN1 -> PA1 */

/*
 * @brief: 延时函数（简单实现）
 * @param: n — 延时计数
 */
static void delay(volatile uint32_t n)
{
    while (n--);
}

/*
 * @brief: 初始化 ADC1，用于读取油门和刹车传感器（12位分辨率）
 * @param: 无
 * @retval: 无
 * @note: 使用 PA0(ADC1_IN0) 和 PA1(ADC1_IN1)，采样时间设为 239.5 周期保证精度
 */
static void ADC_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    ADC_InitTypeDef ADC_InitStructure;

    /* 开启时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_ADC1, ENABLE);

    /* PA0, PA1 配置为模拟输入 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;  /* 模拟输入模式 */
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* ADC1 配置 */
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;           /* 独立模式 */
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;                /* 单次转换 */
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;          /* 非连续 */
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None; /* 软件触发 */
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;         /* 右对齐（12位在低位） */
    ADC_InitStructure.ADC_NbrOfChannel = 1;                      /* 单次单通道 */
    ADC_Init(ADC1, &ADC_InitStructure);

    /* 使能 ADC1 */
    ADC_Cmd(ADC1, ENABLE);

    /* 校准 ADC */
    ADC_ResetCalibration(ADC1);
    while (ADC_GetResetCalibrationStatus(ADC1));
    ADC_StartCalibration(ADC1);
    while (ADC_GetCalibrationStatus(ADC1));
}

/*
 * @brief: 读取指定通道的 ADC 值（12位，0-4095）
 * @param: channel — ADC 通道号（0-15）
 * @retval: 12位 ADC 值（0-4095）
 * @note: 配置采样时间为 239.5 周期，保证输入阻抗较高时也能准确采样
 */
static uint16_t ADC_ReadChannel(uint8_t channel)
{
    /* 配置通道和采样时间（239.5 周期，最慢但最准） */
    ADC_RegularChannelConfig(ADC1, channel, 1, ADC_SampleTime_239Cycles5);

    /* 启动转换 */
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);

    /* 等待转换完成 */
    while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);

    /* 读取结果（12位，0-4095） */
    return ADC_GetConversionValue(ADC1);
}

/*
 * @brief: 将 12 位 ADC 值转换为 8 位油门/刹车值（0-255）
 * @param: adcValue — 12位 ADC 原始值（0-4095）
 * @retval: 8位值（0-255），用于 CAN 报文
 * @note: 使用位移 >>4 相当于除以 16，4095/16 ≈ 255
 */
static uint8_t ConvertADCto8bit(uint16_t adcValue)
{
    /* 右移 4 位：12位 -> 8位（4095 >> 4 = 255） */
    return (uint8_t)(adcValue >> 4);
}

/*
 * @brief: 发送油门 CAN 报文
 * @param: throttleValue — 油门开度 0-255
 * @retval: 0=成功，1=失败
 */
static uint8_t SendThrottleCAN(uint8_t throttleValue)
{
    uint8_t data[4];

    /* 数据格式：
     * data[0] = 油门值（0-255，0表示无油门，255表示满油门）
     * data[1] = 保留/扩展（可放高位或校验）
     * data[2] = 保留
     * data[3] = 保留
     */
    data[0] = throttleValue;
    data[1] = 0;
    data[2] = 0;
    data[3] = 0;

    return CAN_TransmitData(CAN_ID_THROTTLE, 4, data);
}

/*
 * @brief: 发送刹车 CAN 报文
 * @param: brakeValue — 刹车力度 0-255
 * @retval: 0=成功，1=失败
 */
static uint8_t SendBrakeCAN(uint8_t brakeValue)
{
    uint8_t data[4];

    data[0] = brakeValue;
    data[1] = 0;
    data[2] = 0;
    data[3] = 0;

    return CAN_TransmitData(CAN_ID_BRAKE, 4, data);
}

/*
 * @brief: 发送转向灯 CAN 报文
 * @param: leftOn — 左转向灯开关（1=开，0=关）
 * @param: rightOn — 右转向灯开关（1=开，0=关）
 * @param: hazardOn — 双闪灯开关（1=开，0=关）
 * @retval: 无
 */
static void SendTurnSignalCAN(uint8_t leftOn, uint8_t rightOn, uint8_t hazardOn)
{
    uint8_t data[1];

    /* 左转向灯 */
    data[0] = leftOn ? 1 : 0;
    CAN_TransmitData(CAN_ID_LEFT_TURN, 1, data);

    /* 右转向灯 */
    data[0] = rightOn ? 1 : 0;
    CAN_TransmitData(CAN_ID_RIGHT_TURN, 1, data);

    /* 双闪灯 */
    data[0] = hazardOn ? 1 : 0;
    CAN_TransmitData(CAN_ID_HAZARD, 1, data);
}

/*
 * @brief: 主函数
 * @note: 循环读取传感器并发送 CAN 报文
 */
int main(void)
{
    uint16_t throttleAdc, brakeAdc;
    uint8_t throttleValue, brakeValue;
    uint32_t sendCounter = 0;

    /* 初始化 */
    ADC_Init();
    CAN_Init_Normal();  /* 或 CAN_Init_Loopback() 用于测试 */

    /* 如果要做自检，先运行回环测试 */
    /* if (!CAN_LoopbackTest()) { while(1); } */

    while (1) {
        /* ========== 1. 读取传感器 ========== */
        throttleAdc = ADC_ReadChannel(ADC_CHANNEL_THROTTLE);  /* 0-4095 */
        brakeAdc = ADC_ReadChannel(ADC_CHANNEL_BRAKE);        /* 0-4095 */

        /* 转换为 0-255 */
        throttleValue = ConvertADCto8bit(throttleAdc);
        brakeValue = ConvertADCto8bit(brakeAdc);

        /* ========== 2. 发送 CAN 报文 ========== */
        /* 油门报文：每 100ms 发送一次（如果需要更实时，可提高频率） */
        SendThrottleCAN(throttleValue);

        /* 刹车报文 */
        SendBrakeCAN(brakeValue);

        /* 转向灯报文（示例：根据按键状态，这里用假数据演示） */
        /* 实际项目中，应该读取 GPIO 按键状态 */
        /* SendTurnSignalCAN(0, 0, 0);  // 全部关闭 */

        /* ========== 3. 调试打印（可选，通过串口输出到电脑查看） ========== */
        /* 可以通过串口打印 ADC 值，验证是否正确读取 */
        /* printf("ADC: throttle=%d(%d), brake=%d(%d)\r\n",
                  throttleAdc, throttleValue, brakeAdc, brakeValue); */

        /* 延时约 100ms（简单实现，实际可用 SysTick 定时器更精确） */
        delay(100000);

        sendCounter++;
    }
}
