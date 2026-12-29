#include "stm32f10x.h"
#include "Servo.h"
#include "PWM.h"

/*初始化三路舵机共用的 PWM*/
void Servo_Init(void)
{
	PWM_Init();
}


/**
  * 函    数：设置舵机角度
  * 参    数：servo：舵机配置；angle：0~180 度
  * 返 回 值：无
  * 注意事项：超出一端范围的角度会被限制到对应的端点
  */
void Servo_SetAngle(ServoConfig *servo, uint16_t angle)
{
	uint16_t pulseUs;

	if (servo->channel < 1U || servo->channel > 3U)
	{
		return;
	}
	if (angle > 180U)
	{
		angle = 180U;
	}
	pulseUs = (uint16_t)(500U + (uint32_t)angle * 2000U / 180U);
	if (servo->reversed != 0U)
	{
		pulseUs = 3000U - pulseUs;
	}
	PWM_SetPulseUs(servo->channel, pulseUs);
}
