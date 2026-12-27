#ifndef __PIN_H
#define __PIN_H

#include "stm32f10x.h"

/*舵机 PWM：PA0、PA1、PA2 对应 TIM2_CH1、TIM2_CH2、TIM2_CH3*/
#define PIN_SERVO_CLOCK		RCC_APB2Periph_GPIOA
#define PIN_SERVO_PORT		GPIOA
#define PIN_SERVO_1			GPIO_Pin_0
#define PIN_SERVO_2			GPIO_Pin_1
#define PIN_SERVO_3			GPIO_Pin_2
#define PIN_SERVO_PINS		(PIN_SERVO_1 | PIN_SERVO_2 | PIN_SERVO_3)

/*步进电机：旋转轴 PB12、PB13；滑轨 PB14、PB15*/
#define PIN_MOTOR_CLOCK		RCC_APB2Periph_GPIOB
#define PIN_MOTOR_PORT		GPIOB
#define PIN_ROTATE_STEP		GPIO_Pin_12
#define PIN_ROTATE_DIR		GPIO_Pin_13
#define PIN_SLIDE_STEP		GPIO_Pin_14
#define PIN_SLIDE_DIR		GPIO_Pin_15

#endif
