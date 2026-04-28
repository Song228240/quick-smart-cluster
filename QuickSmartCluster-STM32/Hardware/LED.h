#ifndef __LED_H
#define __LED_H

#include "stm32f10x.h"

/* @brief: 用库函数为指定引脚使能 GPIO 时钟并配置为推挽输出（作 LED 用） */
void LED_GPIO_Init(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);

/* @brief: 本板 4 路 LED 引脚的一键初始化：PB11、PB1、PA2、PA3（PA1 改为 PA2，因 PA1/PA0 要做 ADC） */
void LED_init(void);

#endif /* __LED_H */
