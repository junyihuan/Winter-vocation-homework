#ifndef __SERVO_H
#define __SERVO_H

#include "PWM.h"

#define SERVO_SCISSOR_1	0U
#define SERVO_SCISSOR_2	1U
#define SERVO_GRIPPER	2U
#define SERVO_COUNT		3U

#define SERVO_SCISSOR_1_PWM_CHANNEL	1U
#define SERVO_SCISSOR_2_PWM_CHANNEL	2U
#define SERVO_GRIPPER_PWM_CHANNEL	3U
#define SERVO_SCISSOR_1_REVERSED	0U
#define SERVO_SCISSOR_2_REVERSED	0U
#define SERVO_GRIPPER_REVERSED		0U

#define SERVO_PULSE_MIN_US	500U
#define SERVO_PULSE_MAX_US	2500U
#define SERVO_ANGLE_MAX_DEG	180U

#if (SERVO_PULSE_MIN_US < 1U) || (SERVO_PULSE_MAX_US > PWM_MAX_PULSE_US) || (SERVO_PULSE_MIN_US >= SERVO_PULSE_MAX_US)
#error "Servo pulse range is invalid"
#endif
#if (SERVO_ANGLE_MAX_DEG < 1U) || (SERVO_SCISSOR_1_REVERSED > 1U) || (SERVO_SCISSOR_2_REVERSED > 1U) || (SERVO_GRIPPER_REVERSED > 1U)
#error "Servo angle or direction setting is invalid"
#endif

void Servo_Init(void);
void Servo_SetAngle(uint8_t ServoId, uint16_t Angle);

#endif
