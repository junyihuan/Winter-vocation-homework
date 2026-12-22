#ifndef __DELAY_H
#define __DELAY_H

#include "stm32f10x.h"

#define DELAY_US_CHUNK	60000UL
#define DELAY_MS_CHUNK	50UL

void Delay_Init(void);
void Delay_us(uint32_t Us);
void Delay_ms(uint32_t Ms);

#endif
