#ifndef __ADC_H
#define __ADC_H

#include "stm32f10x.h"

/*
 * @brief: 初始化 ADC1 的 PA0 (ADC1_IN0) 和 PA1 (ADC1_IN1) 用于双路 FSR402 读取
 * @param: 无
 * @retval: 无
 * @note: PA0/PA1 都配置为模拟输入模式，ADC1 单次转换、软件触发
 */
void ADC_Init_FSR(void);

/*
 * @brief: 读取指定 ADC 通道 (PA0 或 PA1)
 * @param: channel 0 = PA0 (ADC1_IN0), 1 = PA1 (ADC1_IN1)
 * @retval: 12bit ADC 结果 (0~4095)
 * @note: 切换通道 -> 启动转换 -> 等待完成 -> 读取结果
 */
uint16_t ADC_Read_Channel(uint8_t channel);

/*
 * @brief: 读取 PA0 通道 (ADC1_IN0)，快捷方式
 * @retval: 12bit ADC 结果
 */
uint16_t ADC_Read_PA0(void);

/*
 * @brief: 读取 PA1 通道 (ADC1_IN1)，快捷方式
 * @retval: 12bit ADC 结果
 */
uint16_t ADC_Read_PA1(void);

/*
 * @brief: 将 ADC 原始值转换为电压 (mV)
 * @param: adcValue ADC 原始值 (0~4095)
 * @retval: 电压值，单位毫伏 (0~3300mV)
 */
uint16_t ADC_ValueToVoltage(uint16_t adcValue);

#endif /* __ADC_H */
