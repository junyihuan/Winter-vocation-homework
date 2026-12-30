#include "stm32f10x.h"
#include "Motor.h"

/**
  * 函    数：初始化一路步进电机
  * 参    数：motor：电机配置
  * 返 回 值：无
  * 注意事项：EN+、EN− 保持悬空；上电先让 STEP、DIR 为低电平
  */
void Motor_Init(MotorConfig *motor)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(motor->clock, ENABLE);

	/*STEP、DIR 推挽输出*/
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin = motor->stepPin | motor->dirPin;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(motor->port, &GPIO_InitStructure);

	GPIO_ResetBits(motor->port, motor->stepPin | motor->dirPin);
	motor->remainingPulses = 0U;
	motor->lastStepTick = 0U;
	motor->stepHigh = 0U;
	motor->busy = 0U;
}

/**
  * 函    数：开始按角度控制一路步进电机
  * 参    数：motor：电机配置；angle：角度，正数正转、负数反转；now：当前系统节拍
  * 返 回 值：无
  * 注意事项：只设置方向和剩余脉冲数后立即返回，由 Motor_Update 产生脉冲；
  *           已经处于运动状态时忽略本次调用
  */
void Motor_Start(MotorConfig *motor, int32_t angle, uint32_t now)
{
	uint32_t magnitude;
	uint32_t count;
	uint8_t forward;

	if (motor->busy != 0U || angle == 0)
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

	if ((forward ^ motor->reversed) != 0U)
	{
		GPIO_SetBits(motor->port, motor->dirPin);
	}
	else
	{
		GPIO_ResetBits(motor->port, motor->dirPin);
	}
	motor->remainingPulses = count;
	motor->lastStepTick = now;
	motor->stepHigh = 0U;
	motor->busy = 1U;
}

/**
  * 函    数：更新一路步进电机的输出
  * 参    数：motor：电机配置；now：当前系统节拍
  * 返 回 值：无
  * 注意事项：在 main 的 while (1) 中反复调用；每半个周期翻转一次 STEP，
  *           最后半个周期结束后拉低 STEP 并清除 busy 标志
  */
void Motor_Update(MotorConfig *motor, uint32_t now)
{
	if (motor->busy == 0U || motor->stepHalfPeriodMs == 0U)
	{
		return;
	}
	if ((uint32_t)(now - motor->lastStepTick) < motor->stepHalfPeriodMs)
	{
		return;
	}

	motor->lastStepTick = now;
	if (motor->stepHigh == 0U)
	{
		GPIO_SetBits(motor->port, motor->stepPin);
		motor->stepHigh = 1U;
	}
	else
	{
		GPIO_ResetBits(motor->port, motor->stepPin);
		motor->stepHigh = 0U;
		motor->remainingPulses--;
		if (motor->remainingPulses == 0U)
		{
			motor->busy = 0U;
		}
	}
}

/**
  * 函    数：查询一路步进电机是否仍在运动
  * 参    数：motor：电机配置
  * 返 回 值：1：正在运动；0：已停止
  */
uint8_t Motor_IsBusy(MotorConfig *motor)
{
	return motor->busy;
}
