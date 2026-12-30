#ifndef __MOTOR_H
#define __MOTOR_H



/*把一路步进电机的端口、引脚和运行参数放在一起*/
typedef struct
{
	GPIO_TypeDef *port;		/*STEP、DIR 所在端口*/
	uint32_t clock;			/*端口对应的 APB2 时钟*/
	uint16_t stepPin;		/*STEP 脉冲引脚*/
	uint16_t dirPin;		/*DIR 方向引脚*/
	uint16_t pulsesPerTurn;	/*转一圈需要的脉冲数*/
	uint16_t stepHalfPeriodMs;	/*STEP 高、低电平各持续的毫秒数*/
	uint8_t reversed;		/*1：方向取反；0：不取反*/
	uint32_t remainingPulses;	/*本次运动还剩多少个脉冲*/
	uint32_t lastStepTick;		/*上一次翻转 STEP 时的系统节拍*/
	uint8_t stepHigh;		/*1：STEP 当前为高电平；0：低电平*/
	uint8_t busy;			/*1：电机正在运动；0：已停止*/
} MotorConfig;

void Motor_Init(MotorConfig *motor);
void Motor_Start(MotorConfig *motor, int32_t angle, uint32_t now);
void Motor_Update(MotorConfig *motor, uint32_t now);
uint8_t Motor_IsBusy(MotorConfig *motor);

#endif
