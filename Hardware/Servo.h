#ifndef __SERVO_H /* 防止舵机业务模块头文件被重复包含 */
#define __SERVO_H /* 标记舵机业务模块头文件已经包含 */
/*舵机的 PCA9685 通道和方向放在一起*/
typedef struct /* 定义舵机配置结构体 */
{ /* 开始舵机配置成员 */
	uint8_t channel; /* PCA9685 的通道号，允许范围是 0 到 15 */
	uint8_t reversed; /* 1 表示角度反向，0 表示保持原方向 */
} ServoConfig; /* 舵机配置类型，包含通道和方向 */
/**
  * 函    数：初始化 PCA9685 并启动三路舵机共用 PWM
  * 参    数：无
  * 返 回 值：无
  * 注意事项：只需要在 main 开头调用一次
  */
void Servo_Init(void); /* 对外声明舵机初始化函数 */
/**
  * 函    数：按角度设置指定舵机
  * 参    数：servo 是舵机配置指针；angle 是 0 到 180 度目标角度
  * 返 回 值：无
  * 注意事项：通道必须为 0 到 15；角度超过 180 度时按 180 度处理，reversed 为 1 时用 180 度减目标角
  */
void Servo_SetAngle(ServoConfig *servo, uint16_t angle); /* 对外声明舵机角度设置函数 */
#endif /* __SERVO_H 结束 */
