#ifndef __MOTOR_H
#define __MOTOR_H

#include "stm32f10x.h"

/*把一路步进电机的端口、引脚和运行参数放在一起*/
typedef struct
{
	GPIO_TypeDef *port;		/*STEP、DIR 所在端口*/
	uint32_t clock;			/*端口对应的 APB2 时钟*/
	uint16_t stepPin;		/*STEP 脉冲引脚*/
	uint16_t dirPin;		/*DIR 方向引脚*/
	uint16_t pulsesPerTurn;	/*转一圈需要的脉冲数*/
	uint16_t stepHalfPeriodUs;	/*STEP 高、低电平各持续的微秒数*/
	uint8_t reversed;		/*1：方向取反；0：不取反*/
} MotorConfig;

void Motor_Init(MotorConfig *motor);
void Motor_Move(MotorConfig *motor, int32_t angle);

#endif
