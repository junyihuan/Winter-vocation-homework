#include "stm32f10x.h"
#include "Mission.h"
#include "MissionConfig.h"
#include "Servo.h"
#include "Motor.h"
#include "Delay.h"

static uint32_t Mission_GetRotationSteps(void)
{
	return (MISSION_ROTATE_ANGLE_DEG * MISSION_ROTATE_PULSES_PER_REV
		+ MISSION_ROTATE_FULL_TURN_DEG / 2UL) / MISSION_ROTATE_FULL_TURN_DEG;
}

void Mission_Init(void)
{
	Servo_Init();
	Motor_Init();

	Servo_SetAngle(SERVO_SCISSOR_1, MISSION_SCISSOR_1_START_ANGLE);
	Servo_SetAngle(SERVO_SCISSOR_2, MISSION_SCISSOR_2_START_ANGLE);
	Servo_SetAngle(SERVO_GRIPPER, MISSION_GRIPPER_OPEN_ANGLE);
	Delay_ms(MISSION_INIT_SETTLE_MS);
}

void Mission_RunOnce(void)
{
	uint32_t RotationSteps = Mission_GetRotationSteps();
	uint32_t SlideSteps = MISSION_SLIDE_STEPS;

	/* 旋转、滑行、下降、夹紧、保持夹紧抬升、滑回、转回。 */
	Motor_Rotate((int32_t)RotationSteps);
	Delay_ms(MISSION_ROTATE_SETTLE_MS);

	Motor_Slide((int32_t)SlideSteps);
	Delay_ms(MISSION_SLIDE_SETTLE_MS);

	Servo_SetAngle(SERVO_SCISSOR_1, MISSION_SCISSOR_1_DOWN_ANGLE);
	Servo_SetAngle(SERVO_SCISSOR_2, MISSION_SCISSOR_2_DOWN_ANGLE);
	Delay_ms(MISSION_SCISSOR_DOWN_SETTLE_MS);

	Servo_SetAngle(SERVO_GRIPPER, MISSION_GRIPPER_CLOSE_ANGLE);
	Delay_ms(MISSION_GRIP_SETTLE_MS);

	Servo_SetAngle(SERVO_SCISSOR_1, MISSION_SCISSOR_1_START_ANGLE);
	Servo_SetAngle(SERVO_SCISSOR_2, MISSION_SCISSOR_2_START_ANGLE);
	Delay_ms(MISSION_SCISSOR_UP_SETTLE_MS);

	Motor_Slide(-(int32_t)SlideSteps);
	Delay_ms(MISSION_SLIDE_SETTLE_MS);

	Motor_Rotate(-(int32_t)RotationSteps);
}
