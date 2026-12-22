#ifndef __PWM_H
#define __PWM_H

#include "stm32f10x.h"

#define PWM_TICK_HZ			1000000UL
#define PWM_PERIOD_US		20000UL
#define PWM_MAX_PULSE_US	(PWM_PERIOD_US - 1UL)

void PWM_Init(void);
void PWM_SetPulseUs(uint8_t Channel, uint16_t PulseUs);

#endif
