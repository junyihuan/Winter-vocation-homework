#include "stm32f10x.h"
#include "Delay.h"
#include "Motor.h"

#define MOTOR_STEP_HALF_PERIOD_US		1000U	//改大可降低步进速度
#define MOTOR_ROTATE_DIRECTION_REVERSED	0U		//实机转向相反时改为 1
#define MOTOR_SLIDE_DIRECTION_REVERSED	0U		//实机转向相反时改为 1

/*按指定引脚、方向和数量发送 STEP 脉冲。*/
static void Motor_RunSteps(uint16_t StepPin, uint16_t DirPin, int32_t Steps, uint8_t Reversed)
{
	uint32_t Count;
	uint8_t Forward;
	uint8_t DirHigh;

	if (Steps == 0)
	{
		return;
	}
	if (Steps > 0)
	{
		Count = (uint32_t)Steps;
		Forward = 1U;
	}
	else
	{
		Count = (uint32_t)(-(Steps + 1)) + 1UL;
		Forward = 0U;
	}

	/*共阳接法下，DIR 为高表示正方向。*/
	DirHigh = Forward ^ Reversed;
	if (DirHigh != 0U)
	{
		GPIO_SetBits(GPIOB, DirPin);
	}
	else
	{
		GPIO_ResetBits(GPIOB, DirPin);
	}

	/*UMIP42 要求方向提前至少 50 us，这里留 100 us。*/
	Delay_us(100U);

	while (Count > 0UL)
	{
		GPIO_SetBits(GPIOB, StepPin);
		Delay_us(MOTOR_STEP_HALF_PERIOD_US);
		GPIO_ResetBits(GPIOB, StepPin);
		Delay_us(MOTOR_STEP_HALF_PERIOD_US);
		Count--;
	}
}

/*STM32 输出经 NPN 接 UMIP42；EN 悬空，不使用软件使能。*/
void Motor_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	/*开启时钟*/
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

	/*GPIO初始化*/
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;	//PB12/PB13 旋转 STEP/DIR，PB14/PB15 滑轨 STEP/DIR，推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	GPIO_ResetBits(GPIOB, GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15);
}

/*旋转轴：正数正转，负数反转。*/
void Motor_Rotate(int32_t Steps)
{
	Motor_RunSteps(GPIO_Pin_12, GPIO_Pin_13, Steps, MOTOR_ROTATE_DIRECTION_REVERSED);
}

/*滑轨轴：正数正转，负数反转。*/
void Motor_Slide(int32_t Steps)
{
	Motor_RunSteps(GPIO_Pin_14, GPIO_Pin_15, Steps, MOTOR_SLIDE_DIRECTION_REVERSED);
}
