#include "stm32f10x.h"
#include "Delay.h"
#include "Mission.h"

int main(void)
{
	Delay_Init();
	Mission_Init();
	Mission_RunOnce();

	while (1)
	{
	}
}
