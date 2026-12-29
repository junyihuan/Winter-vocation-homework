#ifndef __PCA9685_REG_H /* 防止 PCA9685 寄存器头文件被重复包含 */
#define __PCA9685_REG_H /* 标记 PCA9685 寄存器头文件已经包含 */
#define PCA9685_ADDRESS 0x80U /* 驱动板 7 位地址 0x40 左移一位；StdPeriph 要求传 8 位写地址 */
#define PCA9685_MODE1 0x00U /* MODE1 模式寄存器 1 的地址 */
#define PCA9685_MODE2 0x01U /* MODE2 模式寄存器 2 的地址 */
#define PCA9685_LED0_ON_L 0x06U /* 通道 0 上升沿计数值低 8 位寄存器地址 */
#define PCA9685_LED0_ON_H 0x07U /* 通道 0 上升沿计数值高 4 位寄存器地址 */
#define PCA9685_LED0_OFF_L 0x08U /* 通道 0 下降沿计数值低 8 位寄存器地址 */
#define PCA9685_LED0_OFF_H 0x09U /* 通道 0 下降沿计数值高 4 位寄存器地址 */
#define PCA9685_ALL_LED_ON_L 0xFAU /* 全部通道共用上升沿低 8 位寄存器地址 */
#define PCA9685_ALL_LED_ON_H 0xFBH /* 全部通道共用上升沿高 4 位寄存器地址 */
#define PCA9685_ALL_LED_OFF_L 0xFCU /* 全部通道共用下降沿低 8 位寄存器地址 */
#define PCA9685_ALL_LED_OFF_H 0xFDU /* 全部通道共用下降沿高 4 位寄存器地址 */
#define PCA9685_PRE_SCALE 0xFEU /* 预分频寄存器地址，决定 16 路共用 PWM 周期的频率 */
#define PCA9685_MODE1_RESTART 0x80U /* MODE1 的 RESTART 位：写 1 重新启动 PWM 输出 */
#define PCA9685_MODE1_AI 0x20U /* MODE1 的 AI 位：寄存器地址自动加 1，支持连续写 4 个字节 */
#define PCA9685_MODE1_SLEEP 0x10U /* MODE1 的 SLEEP 位：进入睡眠以便写预分频值 */
#define PCA9685_MODE1_ALLCALL 0x01U /* MODE1 的 ALLCALL 位：允许响应广播地址 */
#define PCA9685_MODE2_OUTDRV 0x04U /* MODE2 的 OUTDRV 位：选择推挽输出驱动舵机信号 */
#define PCA9685_OSC_FREQ_HZ 25000000UL /* 驱动板内部振荡器的典型频率为 25 MHz */
#define PCA9685_SERVO_FREQ_HZ 50UL /* 三只舵机要求的 PWM 周期频率为 50 Hz */
#define PCA9685_COUNTS 4096UL /* PCA9685 每周期共有 4096 个 12 位计数刻度 */
#define PCA9685_SERVO_MIN_COUNT 102U /* 0 度对应的计数值，约为 500 微秒 */
#define PCA9685_SERVO_MAX_COUNT 512U /* 180 度对应的计数值，约为 2500 微秒 */
#define PCA9685_SERVO_MIN_US 500U /* 舵机允许的最小高电平脉宽，单位微秒 */
#define PCA9685_SERVO_MAX_US 2500U /* 舵机允许的最大高电平脉宽，单位微秒 */
#define PCA9685_CHANNEL_COUNT 16U /* PCA9685 一共提供 16 路 PWM，通道号是 0 到 15 */
#endif /* __PCA9685_REG_H 结束 */
