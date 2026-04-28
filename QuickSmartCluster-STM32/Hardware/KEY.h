#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

/*
 * 按键接法二选一（必须和下面 KEY_PRESSED_IDR 一致）：
 * - 一脚接 MCU 的 IO，一脚接 GND：用 KEY_PRESSED_IDR = 0，内部上拉（IPU），按下为低电平。
 * - 一脚接 MCU 的 IO，一脚接 VCC(3.3V)（你当前这种）：用 KEY_PRESSED_IDR = 1，内部下拉（IPD），未按为低、按下为高电平。
 * 若以后改接法，只改下面这一行数字 0 或 1 即可。
 */
#define KEY_PRESSED_IDR 1U

#if (KEY_PRESSED_IDR == 0U)
#define KEY_INPUT_MODE GPIO_Mode_IPU
#define KEY_READ_PRESSED_BIT  ((uint8_t)Bit_RESET)
#define KEY_READ_RELEASED_BIT ((uint8_t)Bit_SET)
#else
#define KEY_INPUT_MODE GPIO_Mode_IPD
#define KEY_READ_PRESSED_BIT  ((uint8_t)Bit_SET)
#define KEY_READ_RELEASED_BIT ((uint8_t)Bit_RESET)
#endif

/* @brief: 为单个脚配置为输入+上/下拉；与 KEY_PRESSED_IDR 一致 */
void KEY_GPIO_Init(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);

/* @brief: 关 JTAG 留 SWD 后，初始化 B13、A8、A10、A15 为按键 */
void KEY_init(void);

/*
 * @brief: 当前是否为“已按下”状态，统一避免 main 与宏写错
 * @param: GPIOx、GPIO_Pin 待测引脚
 * @retval: 1=按下，0=未按
 */
uint8_t KEY_IsPressedNow(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);

/*
 * @brief: 是否已松手
 * @retval: 1=已松开
 */
uint8_t KEY_IsReleasedNow(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);

#endif /* __KEY_H */
