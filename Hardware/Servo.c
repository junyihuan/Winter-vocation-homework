#include "stm32f10x.h"
#include "Servo.h"
#include "PCA9685.h"

void Servo_Init(void)
{
	PCA9685_Init();
}

void Servo_SetAngle(ServoConfig *servo, uint16_t angle)
{
	uint16_t outputAngle;

	if (servo->channel >= 16U)
	{
		return;
	}
	if (angle > 180U)
	{
		angle = 180U;
	}
	outputAngle = angle;
	if (servo->reversed != 0U)
	{
		outputAngle = 180U - angle;
	}
	PCA9685_SetServoAngle(servo->channel, outputAngle);
}
