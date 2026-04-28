#include "key.h"

/* 与 led.c 中逻辑一致：为指定端口开 APB2 时钟 */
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
}

/*
 * @brief: 用库函数把某一脚配成上拉/下拉输入，便于读按键
 * @param: GPIOx 端口
 * @param: GPIO_Pin 引脚掩码
 * @retval: 无
 */
void KEY_GPIO_Init(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  Board_EnableGPIOClock(GPIOx);

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin;
  /* 模式由 key.h 里 KEY_PRESSED_IDR 决定：上拉+接GND 或 下拉+接 VCC */
  GPIO_InitStructure.GPIO_Mode = KEY_INPUT_MODE;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init(GPIOx, &GPIO_InitStructure);
}

/*
 * @brief: 四路按键与 PA15 引脚
 * @param: 无
 * @retval: 无
 * @note: PA15 默认做 JTAG 的 JTDI，必须关 JTAG 仅保留 SWD 后才能当普通脚；调试用 PA13/14 SWD 不受影响
 */
void KEY_init(void)
{
  /* 操作 AFIO 的 MAPR 前必开 AFIO 时钟，否则对 PA15 的释放无效 */
  RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);
  /* 关 JTAG、保留 SWD，PA15/ PB3/ PB4 可作 GPIO */
  GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);

  /* 映射：B13、A8、A10、A15 作按键；接法见 key.h（如接 VCC 则为内部下拉、按下为高） */
  KEY_GPIO_Init(GPIOB, GPIO_Pin_13);
  KEY_GPIO_Init(GPIOA, GPIO_Pin_8);
  KEY_GPIO_Init(GPIOA, GPIO_Pin_10);
  KEY_GPIO_Init(GPIOA, GPIO_Pin_15);
}

/*
 * @brief: 与 key.h 中 KEY_READ_PRESSED_BIT 一致地判断“按下”
 * @param: GPIOx、GPIO_Pin 来源：要扫描的键
 * @retval: 1=认为按下，0=未按
 */
uint8_t KEY_IsPressedNow(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
  if (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == KEY_READ_PRESSED_BIT) {
    return 1U;
  }
  return 0U;
}

/*
 * @brief: 与 KEY_READ_RELEASED_BIT 一致，用于消抖后等松手
 * @retval: 1=已松开
 */
uint8_t KEY_IsReleasedNow(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
  if (GPIO_ReadInputDataBit(GPIOx, GPIO_Pin) == KEY_READ_RELEASED_BIT) {
    return 1U;
  }
  return 0U;
}
