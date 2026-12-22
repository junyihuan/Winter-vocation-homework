#include "Delay.h"

/* TIM3 自由计数，1 MHz，仅用于轮询延时。 */
void Delay_Init(void)
{
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;

	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
	TIM_InternalClockConfig(TIM3);

	TIM_TimeBaseStructInit(&TIM_TimeBaseInitStructure);
	TIM_TimeBaseInitStructure.TIM_Prescaler = (uint16_t)(SystemCoreClock / 1000000UL - 1UL);
	TIM_TimeBaseInitStructure.TIM_Period = 0xFFFF;
	TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseInitStructure);

	TIM_SetCounter(TIM3, 0);
	TIM_Cmd(TIM3, ENABLE);
}

void Delay_us(uint32_t Us)
{
	uint32_t RemainingUs = Us;
	uint32_t WaitUs;
	uint16_t Start;
	uint16_t Elapsed;

	while (RemainingUs > 0UL)
	{
		WaitUs = (RemainingUs > DELAY_US_CHUNK) ? DELAY_US_CHUNK : RemainingUs;
		Start = TIM_GetCounter(TIM3);
		do
		{
			Elapsed = (uint16_t)(TIM_GetCounter(TIM3) - Start);
		}
		while ((uint32_t)Elapsed < WaitUs);
		RemainingUs -= WaitUs;
	}
}

void Delay_ms(uint32_t Ms)
{
	uint32_t RemainingMs = Ms;
	uint32_t WaitMs;

	while (RemainingMs > 0UL)
	{
		WaitMs = (RemainingMs > DELAY_MS_CHUNK) ? DELAY_MS_CHUNK : RemainingMs;
		Delay_us(WaitMs * 1000UL);
		RemainingMs -= WaitMs;
	}
}
