#ifndef __PWM_H
#define __PWM_H


#define PWM_TICK_HZ			1000000UL//计数频率
#define PWM_PERIOD_US		20000UL//该情况下=ARR+1
#define PWM_MAX_PULSE_US	(PWM_PERIOD_US - 1UL)
/*
CK_PSC(72MHz) PSC预分频值 ARR自动重装载值 CCR比较值
PWM频率   CK_PSC/(PSC+1)/(ARR+1)=PWM_TICK_HZ/(ARR+1)
PWM占空比 CCR/(ARR+1)
PWM分辨率 1/(ARR+1)
*/
void PWM_Init(void);
void PWM_SetPulseUs(uint8_t Channel, uint16_t PulseUs);

#endif
