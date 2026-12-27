#include "stm32f10x.h"
#include "Delay.h"
#include "Servo.h"
#include "Motor.h"
#include "Pin.h"

/*旋转电机：PB12 为 STEP，PB13 为 DIR*/
static MotorConfig rotateMotor =
{
	.port = PIN_MOTOR_PORT,
	.clock = PIN_MOTOR_CLOCK,
	.stepPin = PIN_ROTATE_STEP,
	.dirPin = PIN_ROTATE_DIR,
	.pulsesPerTurn = 3200,
	.stepHalfPeriodUs = 1000,
	.reversed = 0
};

/*滑轨电机：PB14 为 STEP，PB15 为 DIR*/
static MotorConfig slideMotor =
{
	.port = PIN_MOTOR_PORT,
	.clock = PIN_MOTOR_CLOCK,
	.stepPin = PIN_SLIDE_STEP,
	.dirPin = PIN_SLIDE_DIR,
	.pulsesPerTurn = 3200,
	.stepHalfPeriodUs = 1000,
	.reversed = 0
};

/*剪叉舵机 1：PA0 / TIM2_CH1*/
static ServoConfig scissorServo1 =
{
	.channel = 1U,
	.reversed = 0U
};

/*剪叉舵机 2：PA1 / TIM2_CH2*/
static ServoConfig scissorServo2 =
{
	.channel = 2U,
	.reversed = 0U
};

/*夹爪舵机：PA2 / TIM2_CH3*/
static ServoConfig gripperServo =
{
	.channel = 3U,
	.reversed = 0U
};

/*角度参数，按实际机构修改*/
static int32_t rotateAngle = 200;
static int32_t slideAngle = 200;
static uint16_t scissorUpAngle = 90;
static uint16_t scissorDownAngle = 50;
static uint16_t gripperOpenAngle = 40;
static uint16_t gripperCloseAngle = 100;

int main(void)
{
	Delay_Init();
	Servo_Init();
	Motor_Init(&rotateMotor);
	Motor_Init(&slideMotor);
	while (1)
	{
		/*回到起始姿态：剪叉抬起，夹爪张开*/
		Servo_SetAngle(&scissorServo1, scissorUpAngle);
		Servo_SetAngle(&scissorServo2, scissorUpAngle);
		Servo_SetAngle(&gripperServo, gripperOpenAngle);
		Delay_ms(100);

		/*旋转轴、滑轨正向移动*/
		Motor_Move(&rotateMotor, rotateAngle);
		Motor_Move(&slideMotor, slideAngle);
		Delay_ms(100);

		/*剪叉下降*/
		Servo_SetAngle(&scissorServo1, scissorDownAngle);
		Servo_SetAngle(&scissorServo2, scissorDownAngle);
		Delay_ms(100);

		/*夹爪闭合、再张开*/
		Servo_SetAngle(&gripperServo, gripperCloseAngle);
		Delay_ms(100);
		Servo_SetAngle(&gripperServo, gripperOpenAngle);
		Delay_ms(100);

		/*剪叉抬起*/
		Servo_SetAngle(&scissorServo1, scissorUpAngle);
		Servo_SetAngle(&scissorServo2, scissorUpAngle);
		Delay_ms(100);

		/*滑轨、旋转轴反向回到起点*/
		Motor_Move(&slideMotor, -slideAngle);
		Motor_Move(&rotateMotor, -rotateAngle);
		Delay_ms(100);
	}
}
