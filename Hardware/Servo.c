#include "Servo.h"

static const uint8_t g_ServoChannel[SERVO_COUNT] =
{
	SERVO_SCISSOR_1_PWM_CHANNEL,
	SERVO_SCISSOR_2_PWM_CHANNEL,
	SERVO_GRIPPER_PWM_CHANNEL
};

static const uint8_t g_ServoReversed[SERVO_COUNT] =
{
	SERVO_SCISSOR_1_REVERSED,
	SERVO_SCISSOR_2_REVERSED,
	SERVO_GRIPPER_REVERSED
};

void Servo_Init(void)
{
	PWM_Init();
}

void Servo_SetAngle(uint8_t ServoId, uint16_t Angle)
{
	uint16_t PulseSpan;
	uint32_t Offset;
	uint16_t PulseUs;

	if (ServoId >= SERVO_COUNT)
	{
		return;
	}
	if (Angle > SERVO_ANGLE_MAX_DEG)
	{
		Angle = SERVO_ANGLE_MAX_DEG;
	}

	PulseSpan = (uint16_t)(SERVO_PULSE_MAX_US - SERVO_PULSE_MIN_US);
	Offset = ((uint32_t)Angle * PulseSpan + SERVO_ANGLE_MAX_DEG / 2U) / SERVO_ANGLE_MAX_DEG;
	if (g_ServoReversed[ServoId] != 0U)
	{
		Offset = PulseSpan - Offset;
	}
	PulseUs = (uint16_t)(SERVO_PULSE_MIN_US + Offset);
	PWM_SetPulseUs(g_ServoChannel[ServoId], PulseUs);
}
