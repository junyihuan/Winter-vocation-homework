#ifndef __SERVO_H
#define __SERVO_H

typedef struct
{
	uint8_t channel;
	uint8_t reversed;
} ServoConfig;

void Servo_Init(void);
void Servo_SetAngle(ServoConfig *servo, uint16_t angle);

#endif
