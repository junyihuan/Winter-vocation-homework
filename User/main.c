#include "stm32f10x.h"
#include "Servo.h"
#include "Motor.h"
#include "Pin.h"

volatile uint32_t g_SystemTick = 0U;		//每毫秒加1，供主流程和电机判断时间

/*通过细分表改变一个脉冲转动度数
位移用脉冲个数表示
方向由DIR为高还是为低决定
速度由脉冲频率决定，通过改变一个脉冲的周期改变频率*/

/*旋转电机：PB12 为 STEP，PB13 为 DIR*/
MotorConfig rotateMotor =
{
	.port = PIN_MOTOR_PORT,
	.clock = PIN_MOTOR_CLOCK,
	.stepPin = PIN_ROTATE_STEP,
	.dirPin = PIN_ROTATE_DIR,
	.pulsesPerTurn = 3200,
	.stepHalfPeriodMs = 1,
	.reversed = 0
};

/*滑轨电机：PB14 为 STEP，PB15 为 DIR*/
MotorConfig slideMotor =
{
	.port = PIN_MOTOR_PORT,
	.clock = PIN_MOTOR_CLOCK,
	.stepPin = PIN_SLIDE_STEP,
	.dirPin = PIN_SLIDE_DIR,
	.pulsesPerTurn = 3200,
	.stepHalfPeriodMs = 1,
	.reversed = 0
};

/*剪叉舵机 1：PCA9685 的 CH0*/
ServoConfig scissorServo1 =
{
	.channel = 0U,
	.reversed = 0U
};

/*剪叉舵机 2：PCA9685 的 CH1*/
ServoConfig scissorServo2 =
{
	.channel = 1U,
	.reversed = 0U
};

/*夹爪舵机：PCA9685 的 CH2*/
ServoConfig gripperServo =
{
	.channel = 2U,
	.reversed = 0U
};


int32_t rotateAngle = 200;
int32_t slideAngle = 200;
uint16_t scissorUpAngle = 90;
uint16_t scissorDownAngle = 50;
uint16_t gripperOpenAngle = 40;
uint16_t gripperCloseAngle = 100;

/*主流程的步骤编号：每次只处理当前步骤，不阻塞等待*/
enum
{
	PROCESS_START_POSE = 0,
	PROCESS_WAIT_START_POSE,
	PROCESS_ROTATE,
	PROCESS_SLIDE,
	PROCESS_WAIT_SLIDE,
	PROCESS_SCISSOR_DOWN,
	PROCESS_GRIPPER_CLOSE,
	PROCESS_GRIPPER_OPEN,
	PROCESS_SCISSOR_UP,
	PROCESS_SLIDE_BACK,
	PROCESS_ROTATE_BACK,
	PROCESS_WAIT_CYCLE
};

int main(void)
{
	uint8_t processStep = PROCESS_START_POSE;		//当前流程步骤
	uint32_t stepTick = 0U;					//进入当前等待步骤时的系统节拍
	uint32_t now;						//本轮循环的系统节拍

	SysTick_Config(SystemCoreClock / 1000U);		//用标准库把SysTick设为每1ms中断一次
	Servo_Init();
	Motor_Init(&rotateMotor);
	Motor_Init(&slideMotor);
	while (1)
	{
		now = g_SystemTick;
		Motor_Update(&rotateMotor, now);
		Motor_Update(&slideMotor, now);

		switch (processStep)
		{
			case PROCESS_START_POSE:
				/*回到起始姿态：剪叉抬起，夹爪张开*/
				Servo_SetAngle(&scissorServo1, scissorUpAngle);
				Servo_SetAngle(&scissorServo2, scissorUpAngle);
				Servo_SetAngle(&gripperServo, gripperOpenAngle);
				stepTick = now;
				processStep = PROCESS_WAIT_START_POSE;
				break;

			case PROCESS_WAIT_START_POSE:
				if ((uint32_t)(now - stepTick) < 100U)
				{
					break;
				}
				Motor_Start(&rotateMotor, rotateAngle, now);
				processStep = PROCESS_ROTATE;
				break;

			case PROCESS_ROTATE:
				/*旋转轴到位后启动滑轨正向移动*/
				if (Motor_IsBusy(&rotateMotor) != 0U)
				{
					break;
				}
				Motor_Start(&slideMotor, slideAngle, now);
				processStep = PROCESS_SLIDE;
				break;

			case PROCESS_SLIDE:
				if (Motor_IsBusy(&slideMotor) != 0U)
				{
					break;
				}
				stepTick = now;
				processStep = PROCESS_WAIT_SLIDE;
				break;

			case PROCESS_WAIT_SLIDE:
				/*旋转轴、滑轨正向到位后停留100ms*/
				if ((uint32_t)(now - stepTick) < 100U)
				{
					break;
				}
				Servo_SetAngle(&scissorServo1, scissorDownAngle);
				Servo_SetAngle(&scissorServo2, scissorDownAngle);
				stepTick = now;
				processStep = PROCESS_SCISSOR_DOWN;
				break;

			case PROCESS_SCISSOR_DOWN:
				/*剪叉下降到位后闭合夹爪*/
				if ((uint32_t)(now - stepTick) < 100U)
				{
					break;
				}
				Servo_SetAngle(&gripperServo, gripperCloseAngle);
				stepTick = now;
				processStep = PROCESS_GRIPPER_CLOSE;
				break;

			case PROCESS_GRIPPER_CLOSE:
				/*夹爪闭合到位后再张开*/
				if ((uint32_t)(now - stepTick) < 100U)
				{
					break;
				}
				Servo_SetAngle(&gripperServo, gripperOpenAngle);
				stepTick = now;
				processStep = PROCESS_GRIPPER_OPEN;
				break;

			case PROCESS_GRIPPER_OPEN:
				/*夹爪张开到位后抬起剪叉*/
				if ((uint32_t)(now - stepTick) < 100U)
				{
					break;
				}
				Servo_SetAngle(&scissorServo1, scissorUpAngle);
				Servo_SetAngle(&scissorServo2, scissorUpAngle);
				stepTick = now;
				processStep = PROCESS_SCISSOR_UP;
				break;

			case PROCESS_SCISSOR_UP:
				/*剪叉抬起到位后滑轨、旋转轴依次反向回起点*/
				if ((uint32_t)(now - stepTick) < 100U)
				{
					break;
				}
				Motor_Start(&slideMotor, -slideAngle, now);
				processStep = PROCESS_SLIDE_BACK;
				break;

			case PROCESS_SLIDE_BACK:
				if (Motor_IsBusy(&slideMotor) != 0U)
				{
					break;
				}
				Motor_Start(&rotateMotor, -rotateAngle, now);
				processStep = PROCESS_ROTATE_BACK;
				break;

			case PROCESS_ROTATE_BACK:
				if (Motor_IsBusy(&rotateMotor) != 0U)
				{
					break;
				}
				stepTick = now;
				processStep = PROCESS_WAIT_CYCLE;
				break;

			case PROCESS_WAIT_CYCLE:
				/*回到起点并停留100ms后开始下一轮*/
				if ((uint32_t)(now - stepTick) < 100U)
				{
					break;
				}
				processStep = PROCESS_START_POSE;
				break;

			default:
				processStep = PROCESS_START_POSE;
				break;
		}
	}
}
