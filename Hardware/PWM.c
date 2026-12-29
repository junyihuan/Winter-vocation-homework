#include "stm32f10x.h"
#include "Pin.h"
#include "PWM.h"

/* TIM2_CH1/CH2/CH3 -> PA0/PA1/PA2，50 Hz，1 个计数为 1 us。 */
void PWM_Init(void)
{
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
	RCC_APB2PeriphClockCmd(PIN_SERVO_CLOCK, ENABLE);

	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = PIN_SERVO_PINS;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(PIN_SERVO_PORT, &GPIO_InitStructure);

	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	TIM_InternalClockConfig(TIM2);
	TIM_TimeBaseStructInit(&TIM_TimeBaseInitStructure);
	TIM_TimeBaseInitStructure.TIM_Prescaler = (uint16_t)(SystemCoreClock / PWM_TICK_HZ - 1UL);
	TIM_TimeBaseInitStructure.TIM_Period = (uint16_t)(PWM_PERIOD_US - 1UL);
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);
/*
在这个配置下 脉宽（一个脉冲高电平时间）= （CCR ）us
*/
	TIM_OCInitTypeDef TIM_OCInitStructure;
	TIM_OCStructInit(&TIM_OCInitStructure);
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;/* PWM1 模式：计数值<CCR 输出高，>CCR 输出低 */
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
	TIM_OCInitStructure.TIM_Pulse = 0;
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;/* 有效电平为高电平 */
	TIM_OC1Init(TIM2, &TIM_OCInitStructure);
	TIM_OC2Init(TIM2, &TIM_OCInitStructure);
	TIM_OC3Init(TIM2, &TIM_OCInitStructure);

	TIM_OC1PreloadConfig(TIM2, TIM_OCPreload_Enable);
	TIM_OC2PreloadConfig(TIM2, TIM_OCPreload_Enable);
	TIM_OC3PreloadConfig(TIM2, TIM_OCPreload_Enable);
	TIM_ARRPreloadConfig(TIM2, ENABLE);
	TIM_SetCounter(TIM2, 0);
	TIM_Cmd(TIM2, ENABLE);
}

void PWM_SetPulseUs(uint8_t Channel, uint16_t PulseUs)
{
	if ((uint32_t)PulseUs > PWM_MAX_PULSE_US)
	{
		PulseUs = (uint16_t)PWM_MAX_PULSE_US;
	}

	switch (Channel)
	{
		case 1U:
			TIM_SetCompare1(TIM2, PulseUs);
			break;
		case 2U:
			TIM_SetCompare2(TIM2, PulseUs);
			break;
		case 3U:
			TIM_SetCompare3(TIM2, PulseUs);
			break;
		default:
			break;
	}
}
