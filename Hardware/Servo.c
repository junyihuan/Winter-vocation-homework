#include "stm32f10x.h" /* 使用 STM32F10x 标准外设库类型定义 */
#include "Servo.h" /* 使用舵机配置类型和函数声明 */
#include "PCA9685.h" /* 使用 PCA9685 驱动提供的 PWM 设置函数 */
/**
  * 函    数：初始化舵机业务模块的底层驱动
  * 参    数：无
  * 返 回 值：无
  * 注意事项：初始化的是 PCA9685 的 I2C2 接口和 50 Hz 输出，不再占用 TIM2 的三个通道
  */
void Servo_Init(void) /* 函数定义 */
{ /* 语句块开始 */
	PCA9685_Init(); /* 初始化 PCA9685 的 PB10/PB11 和 16 路 PWM */
} /* 语句块结束 */
/**
  * 函    数：设置舵机角度
  * 参    数：servo 是舵机配置指针；angle 是 0 到 180 度目标角度
  * 返 回 值：无
  * 注意事项：通道参数改为 PCA9685 的 0 到 15；reversed 仍用 180 度减目标角度实现反向
  */
void Servo_SetAngle(ServoConfig *servo, uint16_t angle) /* 函数定义 */
{ /* 语句块开始 */
	uint16_t outputAngle; /* 保存经过限幅和方向处理后的输出角度 */
	if (servo->channel >= 16U) /* PCA9685 只有 0 到 15 共 16 个输出通道 */
	{ /* 语句块开始 */
		return; /* 通道非法时直接返回，避免控制到无关通道 */
	} /* 语句块结束 */
	if (angle > 180U) /* 逻辑角度最大为 180 度 */
	{ /* 语句块开始 */
		angle = 180U; /* 超过上限的角度限制为 180 度 */
	} /* 语句块结束 */
	outputAngle = angle; /* 默认方向时输出角度等于输入角度 */
	if (servo->reversed != 0U) /* 配置为反向时需要翻转角度 */
	{ /* 语句块开始 */
		outputAngle = 180U - angle; /* 用 180 度减输入角，反转舵机转动方向 */
	} /* 语句块结束 */
	PCA9685_SetServoAngle(servo->channel, outputAngle); /* 让底层把最终角度换算成 PWM 并写入对应通道 */
} /* 语句块结束 */
