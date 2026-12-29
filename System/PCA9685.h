#ifndef __PCA9685_H /* 防止 PCA9685 驱动头文件被重复包含 */
#define __PCA9685_H /* 标记 PCA9685 驱动头文件已经包含 */
/**
  * 函    数：初始化 PCA9685 的 I2C 引脚并配置成 50 Hz 的 16 路 PWM 输出
  * 参    数：无
  * 返 回 值：无
  * 注意事项：调用前不要求先初始化 GPIO 或 I2C2；驱动固定使用 PB10/PB11，接线见 Pin.h
  */
void PCA9685_Init(void); /* 对外声明 PCA9685 初始化函数 */
/**
  * 函    数：读取 PCA9685 的一个 8 位寄存器
  * 参    数：RegisterAddress 是寄存器地址，范围由 PCA9685_Reg.h 定义
  * 返 回 值：读到的寄存器值；I2C 无应答或超时后返回 0xFF
  * 注意事项：读操作失败时会自动恢复 I2C 总线并最多重试 3 次
  */
uint8_t PCA9685_ReadReg(uint8_t RegisterAddress); /* 对外声明单寄存器读取函数 */
/**
  * 函    数：向 PCA9685 的一个 8 位寄存器写入数据
  * 参    数：RegisterAddress 是寄存器地址，Data 是要写入的 8 位数据
  * 返 回 值：1 表示写入成功，0 表示 3 次发送都失败
  * 注意事项：写失败时会自动恢复 I2C 总线后重试
  */
uint8_t PCA9685_WriteReg(uint8_t RegisterAddress, uint8_t Data); /* 对外声明单寄存器写入函数 */
/**
  * 函    数：设置指定通道的 12 位 PWM 上升沿和下降沿计数值
  * 参    数：Channel 是通道号 0 到 15；OnCount 是上升沿计数值 0 到 4095；OffCount 是下降沿计数值 0 到 4095
  * 返 回 值：无
  * 注意事项：通道号超过 15 会直接返回；计数值会按 12 位掩码截断，OnCount 为 0 表示该周期从起点开始输出高电平
  */
void PCA9685_SetPWM(uint8_t Channel, uint16_t OnCount, uint16_t OffCount); /* 对外声明 12 位 PWM 设置函数 */
/**
  * 函    数：给指定通道输出指定脉宽的舵机 PWM
  * 参    数：Channel 是通道号 0 到 15；PulseUs 是高电平时间，单位微秒，允许范围 500 到 2500
  * 返 回 值：无
  * 注意事项：PulseUs 超出范围会被限制到 500 或 2500 微秒
  */
void PCA9685_SetServoUs(uint8_t Channel, uint16_t PulseUs); /* 对外声明舵机脉宽设置函数 */
/**
  * 函    数：按 0 到 180 度把角度换算成舵机 PWM 并写入指定通道
  * 参    数：Channel 是通道号 0 到 15；Angle 是目标角度，超过 180 度按 180 度处理
  * 返 回 值：无
  * 注意事项：这里按 500 到 2500 微秒对应 0 到 180 度线性映射，实际机械角度还取决于舵机安装与限位
  */
void PCA9685_SetServoAngle(uint8_t Channel, uint8_t Angle); /* 对外声明舵机角度设置函数 */
#endif /* __PCA9685_H 结束 */
