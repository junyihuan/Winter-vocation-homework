#ifndef __SERVO_H
#define __SERVO_H

#include "stm32f10x.h"

/*舵机的 PWM 通道和方向放在一起*/
typedef struct
{
	uint8_t channel;	/*PWM 通道：1、2、3*/
	uint8_t reversed;	/*1：角度取反；0：不取反*/
} ServoConfig;

void Servo_Init(void);
void Servo_SetAngle(ServoConfig *servo, uint16_t angle);

#endif
