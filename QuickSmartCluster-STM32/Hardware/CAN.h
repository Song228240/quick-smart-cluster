#ifndef __CAN_H
#define __CAN_H

#include "stm32f10x.h"

/*
 * CAN 报文 ID 定义
 * 上位机通过 ID 识别数据来源
 */
#define CAN_ID_LEFT_TURN    0x100  /* 左转向灯 */
#define CAN_ID_RIGHT_TURN   0x101  /* 右转向灯 */
#define CAN_ID_BRAKE        0x200  /* 刹车 */
#define CAN_ID_THROTTLE     0x201  /* 油门 */

/*
 * @brief: 初始化 CAN1，配置为 Loopback 模式，用于自检
 * @param: 无
 * @retval: 无
 * @note: 使用 PA11(CAN_RX)/PA12(CAN_TX)，波特率 125k，FIFO0 接收
 */
void CAN_Init_Loopback(void);

/*
 * @brief: 初始化 CAN1，配置为 Normal 模式，用于实际通信
 * @param: 无
 * @retval: 无
 * @note: 使用 PA11/PA12，波特率 125k
 */
void CAN_Init_Normal(void);

/*
 * @brief: 发送一帧标准 ID 数据到 CAN 总线
 * @param: id   标准 ID (11bit，0x000~0x7FF)
 * @param: len  数据长度 (0~8)
 * @param: data 数据指针
 * @retval: 0=成功，1=发送超时失败
 */
uint8_t CAN_TransmitData(uint32_t id, uint8_t len, uint8_t *data);

/*
 * @brief: 检查 FIFO0 是否有待接收的消息
 * @param: 无
 * @retval: 1=有消息，0=无消息
 */
uint8_t CAN_HasPendingMessage(void);

/*
 * @brief: 从 FIFO0 接收一帧 CAN 消息
 * @param: id   输出：接收到的 ID
 * @param: len  输出：数据长度
 * @param: data 输出：数据缓冲区 (至少8字节)
 * @retval: 0=成功，1=无消息或失败
 * @note: 调用前先用 CAN_HasPendingMessage() 检查
 */
uint8_t CAN_ReceiveData(uint32_t *id, uint8_t *len, uint8_t *data);

/*
 * @brief: Loopback 自检，发送一帧并验证能否收到
 * @param: 无
 * @retval: 1=自检通过，0=自检失败
 */
uint8_t CAN_LoopbackTest(void);

#endif /* __CAN_H */
