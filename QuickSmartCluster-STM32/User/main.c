#include "stm32f10x.h"
#include "led.h"
#include "key.h"
#include "OLED.h"
#include "Delay.h"
#include "ADC.h"
#include "CAN.h"

/*
 * 系统功能定义
 * - CAN1: PA11(RX)/PA12(TX)，波特率125k
 * - ADC: PA0(FSR#1刹车), PA1(FSR#2油门)
 * - 左转向按钮: PB13，控制 PB11(左转向灯)闪烁
 * - 右转向按钮: PA10，控制 PA2(右转向灯)闪烁
 * - 双闪按钮: PA8(A8)，控制 PB11+A2(左右灯同时闪烁)
 * - 刹车灯: PA3 + PB1，刹车时亮，松刹车灭
 * - CAN报文ID: 0x100左转向, 0x101右转向, 0x200刹车, 0x201油门
 */

/* 按键等待松开标志 */
static uint8_t s_waitB13 = 0U;  /* 左转向按钮 */
static uint8_t s_waitA10 = 0U;  /* 右转向按钮 */
static uint8_t s_waitA8 = 0U;   /* A8双闪按钮 */

/* 转向灯闪烁状态 */
static uint8_t s_leftTurnOn = 0U;   /* 1=左转向开启 */
static uint8_t s_rightTurnOn = 0U;  /* 1=右转向开启 */
static uint8_t s_hazardOn = 0U;     /* 1=双闪开启（A8按钮控制） */
static uint8_t s_blinkState = 0U; /* 0=灯灭, 1=灯亮 */
static uint32_t s_blinkTick = 0U; /* 闪烁计时 */

/* 刹车状态 */
static uint8_t s_brakeOn = 0U;

/* CAN Loopback自检结果 */
static uint8_t s_canSelfTestOK = 0U;

/*
 * @brief: 发送CAN报文（转向/刹车/油门事件）
 * @param: id CAN_ID_xxx
 * @param: state 0=关/松，1=开/按
 * @param: value 模拟量（如ADC值）
 */
static void SendCAN_Event(uint32_t id, uint8_t state, uint16_t value)
{
	uint8_t data[4];
	data[0] = state;       /* 开关状态 */
	data[1] = (value >> 8) & 0xFF;  /* 高字节 */
	data[2] = value & 0xFF;         /* 低字节 */
	data[3] = 0;           /* 预留 */
	CAN_TransmitData(id, 4, data);
}

/*
 * @brief: 初始化所有外设
 */
static void System_Init(void)
{
	uint8_t canTestResult = 0;
	uint32_t retry = 3;

	/* 1. 初始化按键和LED */
	KEY_init();
	LED_init();

	/* 2. 初始化ADC（两路FSR） */
	ADC_Init_FSR();

	/* 3. 初始化OLED显示 */
	OLED_Init();
	OLED_Clear();
	OLED_ShowString(1, 1, "System Init");
	OLED_ShowString(2, 1, "CAN Test...");

	/* 4. CAN Loopback自检（重试3次） */
	while (retry--) {
		CAN_Init_Loopback();
		if (CAN_LoopbackTest()) {
			canTestResult = 1;
			break;
		}
		Delay_ms(100);
	}

	/* 显示自检结果 */
	if (canTestResult) {
		OLED_ShowString(3, 1, "CAN:OK");
		s_canSelfTestOK = 1;
		/* 自检通过，切换到Normal模式准备实际通信 */
		CAN_Init_Normal();
	} else {
		OLED_ShowString(3, 1, "CAN:FAIL");
		s_canSelfTestOK = 0;
	}

	Delay_ms(500);
	OLED_Clear();

	/* 主界面显示 */
	OLED_ShowString(1, 1, "L:off R:off H:of");  /* 第1行：左/右/双闪状态 */
	OLED_ShowString(2, 1, "B:0mV  T:0mV");     /* 第2行：FSR数值 */
	OLED_ShowString(3, 1, "Brake:off");         /* 第3行：刹车状态 */
	OLED_ShowString(4, 1, "CAN:Ready");         /* 第4行：CAN状态 */
}

/*
 * @brief: 更新转向灯闪烁（周期约 500ms）
 * 注意：双闪(hazard)开启时，左右灯同步闪烁，优先级最高
 */
static void Update_TurnSignals(void)
{
	s_blinkTick++;
	if (s_blinkTick >= 10) {  /* 10 * 50ms = 500ms */
		s_blinkTick = 0;
		s_blinkState = !s_blinkState;

		/* 双闪模式：左右灯同步闪烁 */
		if (s_hazardOn) {
			if (s_blinkState) {
				GPIO_SetBits(GPIOB, GPIO_Pin_11);  /* B11亮 */
				GPIO_SetBits(GPIOA, GPIO_Pin_2);   /* A2亮 */
			} else {
				GPIO_ResetBits(GPIOB, GPIO_Pin_11); /* B11灭 */
				GPIO_ResetBits(GPIOA, GPIO_Pin_2);  /* A2灭 */
			}
		} else {
			/* 左转向闪烁（单独控制） */
			if (s_leftTurnOn) {
				if (s_blinkState) {
					GPIO_SetBits(GPIOB, GPIO_Pin_11);  /* PB11亮 */
				} else {
					GPIO_ResetBits(GPIOB, GPIO_Pin_11); /* PB11灭 */
				}
			} else {
				GPIO_ResetBits(GPIOB, GPIO_Pin_11);  /* 关闭 */
			}

			/* 右转向闪烁（单独控制） */
			if (s_rightTurnOn) {
				if (s_blinkState) {
					GPIO_SetBits(GPIOA, GPIO_Pin_2);   /* PA2亮 */
				} else {
					GPIO_ResetBits(GPIOA, GPIO_Pin_2); /* PA2灭 */
				}
			} else {
				GPIO_ResetBits(GPIOA, GPIO_Pin_2);   /* 关闭 */
			}
		}
	}
}

/*
 * @brief: 处理左转向按钮（PB13）
 */
static void Handle_LeftTurn_Button(void)
{
	if (s_waitB13) {
		if (KEY_IsReleasedNow(GPIOB, GPIO_Pin_13)) {
			s_waitB13 = 0U;
		}
	} else {
		if (KEY_IsPressedNow(GPIOB, GPIO_Pin_13)) {
			Delay_ms(20U);
			if (KEY_IsPressedNow(GPIOB, GPIO_Pin_13)) {
				s_leftTurnOn = !s_leftTurnOn;  /* 取反状态 */
				s_waitB13 = 1U;

				/* OLED显示 */
				OLED_ShowString(1, 3, s_leftTurnOn ? "on " : "off");

				/* CAN发送 */
				SendCAN_Event(CAN_ID_LEFT_TURN, s_leftTurnOn, 0);
			}
		}
	}
}

/*
 * @brief: 处理右转向按钮（PA10）
 */
static void Handle_RightTurn_Button(void)
{
	if (s_waitA10) {
		if (KEY_IsReleasedNow(GPIOA, GPIO_Pin_10)) {
			s_waitA10 = 0U;
		}
	} else {
		if (KEY_IsPressedNow(GPIOA, GPIO_Pin_10)) {
			Delay_ms(20U);
			if (KEY_IsPressedNow(GPIOA, GPIO_Pin_10)) {
				s_rightTurnOn = !s_rightTurnOn;  /* 取反状态 */
				s_waitA10 = 1U;

				/* OLED显示，第1行右转向状态 */
				OLED_ShowString(1, 10, s_rightTurnOn ? "on " : "off");

				/* CAN发送 */
				SendCAN_Event(CAN_ID_RIGHT_TURN, s_rightTurnOn, 0);
			}
		}
	}
}

/*
 * @brief: 处理A8双闪按钮（危险报警闪光灯）
 * 按下A8，B11和A2同时同步闪烁
 */
static void Handle_Hazard_Button(void)
{
	if (s_waitA8) {
		if (KEY_IsReleasedNow(GPIOA, GPIO_Pin_8)) {
			s_waitA8 = 0U;
		}
	} else {
		if (KEY_IsPressedNow(GPIOA, GPIO_Pin_8)) {
			Delay_ms(20U);
			if (KEY_IsPressedNow(GPIOA, GPIO_Pin_8)) {
				s_hazardOn = !s_hazardOn;  /* 取反双闪状态 */
				s_waitA8 = 1U;

				/* OLED显示双闪状态，第1行最后 */
				OLED_ShowString(1, 14, s_hazardOn ? "H:on" : "H:of");

				/* 如果双闪关闭，确保左右灯也关闭（等待下次单独控制） */
				if (!s_hazardOn) {
					GPIO_ResetBits(GPIOB, GPIO_Pin_11);
					GPIO_ResetBits(GPIOA, GPIO_Pin_2);
				}
			}
		}
	}
}

/*
 * @brief: 处理刹车（FSR#1 PA0）
 */
static void Handle_Brake_FSR(void)
{
	uint16_t adcValue = ADC_Read_PA0();
	uint16_t voltage = ADC_ValueToVoltage(adcValue);
	uint8_t brakeActive;

	/* 显示电压值到OLED第2行 */
	OLED_ShowString(2, 3, "    ");  /* 清除旧值 */
	OLED_ShowNum(2, 3, voltage, 4);

	/*
	 * 刹车检测逻辑（FSR特性：未按压时阻值小，电压接近3.3V约3300）
	 * - ADC原始值 > 3150：视为未按下刹车（松脚时电压高）
	 * - ADC原始值 <= 3150：视为按下刹车（按压后阻值变大，电压下降）
	 */
	brakeActive = (adcValue <= 3150U) ? 1U : 0U;

	if (brakeActive != s_brakeOn) {
		s_brakeOn = brakeActive;

		/* 控制刹车灯 PA3 和 PB1 */
		if (s_brakeOn) {
			GPIO_SetBits(GPIOA, GPIO_Pin_3);
			GPIO_SetBits(GPIOB, GPIO_Pin_1);
			OLED_ShowString(3, 8, "on ");
		} else {
			GPIO_ResetBits(GPIOA, GPIO_Pin_3);
			GPIO_ResetBits(GPIOB, GPIO_Pin_1);
			OLED_ShowString(3, 8, "off");
		}

		/* CAN发送 */
		SendCAN_Event(CAN_ID_BRAKE, s_brakeOn, voltage);
	}
}

/*
 * @brief: 处理油门（FSR#2 PA1）- 暂时只读取和发送，不控制灯
 */
static void Handle_Throttle_FSR(void)
{
	uint16_t adcValue = ADC_Read_PA1();
	uint16_t voltage = ADC_ValueToVoltage(adcValue);
	static uint8_t prevSent = 0U;
	static uint32_t throttleTick = 0U;

	/* 显示ADC值到OLED第2行 */
	OLED_ShowString(2, 12, "    ");
	OLED_ShowNum(2, 12, voltage, 4);

	/* 油门暂时不控制灯，只定时发送CAN（避免频繁发送） */
	throttleTick++;
	if (throttleTick >= 20) {  /* 约1秒发一次 */
		throttleTick = 0;
		SendCAN_Event(CAN_ID_THROTTLE, 0, voltage);
	}
}

/*
 * @brief: 处理CAN接收（显示或调试）
 */
static void Handle_CAN_Receive(void)
{
	uint32_t rxId;
	uint8_t rxLen;
	uint8_t rxData[8];

	/* 轮询接收 */
	while (CAN_HasPendingMessage()) {
		if (CAN_ReceiveData(&rxId, &rxLen, rxData) == 0) {
			/* 收到数据，这里可以添加调试显示 */
			/* 例如：显示收到的ID到第4行 */
			/* OLED_ShowNum(4, 5, rxId, 3); */
		}
	}
}

int main(void)
{
	System_Init();

	while (1) {
		/* 处理左转向按钮 */
		Handle_LeftTurn_Button();

		/* 处理右转向按钮 */
		Handle_RightTurn_Button();

		/* 处理A8双闪按钮 */
		Handle_Hazard_Button();

		/* 处理FSR传感器 */
		Handle_Brake_FSR();
		Handle_Throttle_FSR();

		/* 更新转向灯闪烁 */
		Update_TurnSignals();

		/* 处理CAN接收 */
		Handle_CAN_Receive();

		Delay_ms(50U);  /* 主循环50ms节拍 */
	}
}
