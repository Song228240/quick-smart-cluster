#ifndef __CAN_H
#define __CAN_H

#include "stm32f10x.h"

/*
 * CAN 报文 ID 定义
 * 上位机 / Linux 端（Qt SocketCAN）与 MCU 使用相同 ID，便于对端识别数据来源
 */
#define CAN_ID_LEFT_TURN    0x100  /* 左转向灯 */
#define CAN_ID_RIGHT_TURN   0x101  /* 右转向灯 */
#define CAN_ID_HAZARD       0x102  /* 双闪灯（危险报警灯） */
#define CAN_ID_BRAKE        0x200  /* 刹车 */
#define CAN_ID_THROTTLE     0x201  /* 油门 */

/*
 * @brief: 与 IMX 端 docs/CAN_Protocol.md 对齐的数据载荷（STM32→IMX，DLC 建议为 4）
 * @note: data[0]=state，data[1]=value(0～255)，data[2]=type（刹车分级等），data[3]=reserved（0）；勿再将 data[1]:data[2] 拼成 16 位大端交给上位机解析。
 */

/*
 * @brief: 初始化 CAN1，配置为 Loopback 模式，用于自检（内部回环，不经过外部收发器）
 * @param: 无
 * @retval: 无
 * @note: 使用 PA11(CAN_RX)/PA12(CAN_TX)，波特率 125k，FIFO0 接收；与参考手册中 bxCAN 章节一致
 */
void CAN_Init_Loopback(void);

/*
 * @brief: 初始化 CAN1，配置为 Normal 模式，用于实际与收发器、总线通信
 * @param: 无
 * @retval: 无
 * @note: 使用 PA11/PA12，波特率 125k；外接 TJA1050 等收发器时须用本模式
 */
void CAN_Init_Normal(void);

/*
 * @brief: 发送一帧标准 ID 数据到 CAN 总线
 * @param: id   标准 ID (11bit，0x000~0x7FF)
 * @param: len  数据长度 (0~8)
 * @param: data 数据指针，来自应用层缓冲区
 * @retval: 0=成功，1=发送超时或邮箱满失败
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
 * @param: id   输出：接收到的 ID（标准帧为 StdId）
 * @param: len  输出：数据长度 DLC
 * @param: data 输出：数据缓冲区 (至少 8 字节)，由调用方分配
 * @retval: 0=成功，1=无消息或失败
 * @note: 调用前可用 CAN_HasPendingMessage() 检查；远程帧时 len 为 0
 */
uint8_t CAN_ReceiveData(uint32_t *id, uint8_t *len, uint8_t *data);

/*
 * @brief: Loopback 自检：发送一帧并验证本机 FIFO 能否收到相同内容
 * @param: 无
 * @retval: 1=自检通过，0=自检失败
 */
uint8_t CAN_LoopbackTest(void);

#endif /* __CAN_H */
