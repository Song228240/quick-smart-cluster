#include "led.h"

/*
 * @brief: 按端口打开 APB2 上的 GPIO 时钟，供本文件内 LED/按键等初始化复用
 * @param: GPIOx 来自标准库的 GPIOA/B/… 外设基址；来源：调用方传入
 * @retval: 无
 */
static void Board_EnableGPIOClock(GPIO_TypeDef *GPIOx)
{
  if (GPIOx == GPIOA) {
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
  } else if (GPIOx == GPIOB) {
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
  } else if (GPIOx == GPIOC) {
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
  } else if (GPIOx == GPIOD) {
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);
  } else if (GPIOx == GPIOE) {
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOE, ENABLE);
  }
  /* 其它封装的端口若未在工程中用到可再扩展 */
}

/*
 * @brief: 为任意一个 GPIO 引脚配置为推挽输出，默认电平为低（熄灯，假定 LED 为共阳/高电平亮）
 * @param: GPIOx 端口号，来源：如 GPIOA、GPIOB
 * @param: GPIO_Pin 引脚掩码，来源：如 GPIO_Pin_1
 * @retval: 无
 */
void LED_GPIO_Init(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  Board_EnableGPIOClock(GPIOx);

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin;
  /* 推挽输出，驱动能力足够点亮常见 LED；速度可按需求改为 2MHz/10MHz */
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init(GPIOx, &GPIO_InitStructure);

  /* 初始熄灭：低电平；若你的硬件是低电平亮，请把下面改成 SetBits 或到硬件上取反 */
  GPIO_ResetBits(GPIOx, GPIO_Pin);
}

/*
 * @brief: 本模板要求的 4 个 LED 引脚集中初始化
 * @param: 无
 * @retval: 无
 */
void LED_init(void)
{
  /* PB11、PB1 */
  LED_GPIO_Init(GPIOB, GPIO_Pin_11);
  LED_GPIO_Init(GPIOB, GPIO_Pin_1);
  /* PA2、PA3（PA1 改为 PA2，因 PA1/PA0 要做 ADC） */
  LED_GPIO_Init(GPIOA, GPIO_Pin_2);
  LED_GPIO_Init(GPIOA, GPIO_Pin_3);
}
