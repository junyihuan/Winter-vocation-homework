#include "stm32f10x.h"
#include "Delay.h"
#include "Motor.h"

/**
  * 函    数：初始化一路步进电机
  * 参    数：motor：电机配置
  * 返 回 值：无
  * 注意事项：EN+、EN− 保持悬空
  */
void Motor_Init(MotorConfig *motor)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	/*开启端口时钟*/
	RCC_APB2PeriphClockCmd(motor->clock, ENABLE);

	/*STEP、DIR 推挽输出*/
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin = motor->stepPin | motor->dirPin;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(motor->port, &GPIO_InitStructure);

	/*空闲时保持低电平*/
	GPIO_ResetBits(motor->port, motor->stepPin | motor->dirPin);
}

/**
  * 函    数：按角度控制一路步进电机
  * 参    数：motor：电机配置；angle：角度，正数正转、负数反转
  * 返 回 值：无
  * 注意事项：按四舍五入把角度换算成脉冲数
  */
void Motor_Move(MotorConfig *motor, int32_t angle)
{
	uint32_t magnitude;
	uint32_t count;
	uint8_t forward;

	if (angle == 0)
	{
		return;
	}

	/*取角度绝对值，最小的负数也不会溢出*/
	if (angle > 0)
	{
		magnitude = (uint32_t)angle;
		forward = 1U;
	}
	else
	{
		magnitude = (uint32_t)(-(angle + 1)) + 1UL;
		forward = 0U;
	}
	count = (magnitude * motor->pulsesPerTurn + 180UL) / 360UL;
	if (count == 0UL)
	{
		return;
	}

	/*先给方向，等待 100 us 后再发脉冲*/
	if ((forward ^ motor->reversed) != 0U)
	{
		GPIO_SetBits(motor->port, motor->dirPin);
	}
	else
	{
		GPIO_ResetBits(motor->port, motor->dirPin);
	}
	Delay_us(100U);

	/*STEP 拉高再拉低，输出一个脉冲*/
	while (count > 0UL)
	{
		GPIO_SetBits(motor->port, motor->stepPin);
		Delay_us(motor->stepHalfPeriodUs);
		GPIO_ResetBits(motor->port, motor->stepPin);
		Delay_us(motor->stepHalfPeriodUs);
		count--;
	}
}
