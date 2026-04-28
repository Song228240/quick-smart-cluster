#include "ADC.h"

/*
 * @brief: 初始化 ADC1 的 PA0 (ADC1_IN0) 和 PA1 (ADC1_IN1) 用于双路 FSR402 读取
 * @param: 无
 * @retval: 无
 * @note:
 *   1. 开启 GPIOA 和 ADC1 的时钟
 *   2. PA0、PA1 设为模拟输入模式 (AIN)
 *   3. ADC1 配置为独立模式、单通道、单次转换、软件触发、右对齐
 *   4. 校准 ADC 以减少误差
 */
void ADC_Init_FSR(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	ADC_InitTypeDef ADC_InitStructure;

	/* 1. 开启 GPIOA 时钟 (APB2) 和 ADC1 时钟 (APB2) */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_ADC1, ENABLE);

	/* 2. 同时配置 PA0 和 PA1 为模拟输入 (高阻态，不经过数字输入施密特触发器) */
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;  /* PA0 和 PA1 */
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;         /* 模拟输入模式 */
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	/* 3. 配置 ADC1 时钟分频 (APB2 72MHz / 6 = 12MHz，ADC 不超过 14MHz) */
	RCC_ADCCLKConfig(RCC_PCLK2_Div6);

	/* 4. ADC1 初始化配置 */
	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;           /* 独立模式 */
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;                /* 单通道扫描关闭 */
	ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;          /* 单次转换模式 */
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None; /* 软件触发 */
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;       /* 右对齐 */
	ADC_InitStructure.ADC_NbrOfChannel = 1;                      /* 每次只转换 1 个通道 */
	ADC_Init(ADC1, &ADC_InitStructure);

	/* 5. 使能 ADC1 */
	ADC_Cmd(ADC1, ENABLE);

	/* 6. 校准 ADC (重要，减少零点误差) */
	ADC_ResetCalibration(ADC1);
	while (ADC_GetResetCalibrationStatus(ADC1) == SET);
	ADC_StartCalibration(ADC1);
	while (ADC_GetCalibrationStatus(ADC1) == SET);
}

/*
 * @brief: 读取指定 ADC 通道
 * @param: channel 0 = PA0 (ADC_Channel_0), 1 = PA1 (ADC_Channel_1)
 * @retval: 12bit ADC 结果 (0~4095)
 * @note: 先切换通道配置，再启动转换并等待完成
 */
uint16_t ADC_Read_Channel(uint8_t channel)
{
	uint8_t adcChannel;

	/* 选择通道 */
	if (channel == 1) {
		adcChannel = ADC_Channel_1;  /* PA1 */
	} else {
		adcChannel = ADC_Channel_0;  /* PA0 (默认) */
	}

	/* 配置规则组通道：序列1，采样时间 239.5 周期 (较慢但更稳定) */
	ADC_RegularChannelConfig(ADC1, adcChannel, 1, ADC_SampleTime_239Cycles5);

	/* 软件触发 ADC 转换 */
	ADC_SoftwareStartConvCmd(ADC1, ENABLE);

	/* 等待转换完成 (EOC 标志置位) */
	while (ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);

	/* 读取转换结果 */
	return ADC_GetConversionValue(ADC1);
}

/*
 * @brief: 读取 PA0 通道 (快捷方式)
 * @retval: 12bit ADC 结果
 */
uint16_t ADC_Read_PA0(void)
{
	return ADC_Read_Channel(0);
}

/*
 * @brief: 读取 PA1 通道 (快捷方式)
 * @retval: 12bit ADC 结果
 */
uint16_t ADC_Read_PA1(void)
{
	return ADC_Read_Channel(1);
}

/*
 * @brief: 将 ADC 值转换为电压 (mV)
 * @param: adcValue 0~4095
 * @retval: 电压值 (mV)，0~3300
 * @note: 公式: V = adcValue * 3300 / 4095
 */
uint16_t ADC_ValueToVoltage(uint16_t adcValue)
{
	/* 防止溢出，先转 32bit 计算 */
	uint32_t voltage = ((uint32_t)adcValue * 3300U) / 4095U;
	return (uint16_t)voltage;
}
