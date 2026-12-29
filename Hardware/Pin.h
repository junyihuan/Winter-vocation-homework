#ifndef __PIN_H /* 防止引脚映射头文件被重复包含 */
#define __PIN_H /* 标记引脚映射头文件已经包含 */
/*舵机驱动板 PCA9685：PB10 接 SCL，PB11 接 SDA*/
#define PIN_PCA9685_I2C_CLOCK		RCC_APB1Periph_I2C2 /* I2C2 外设时钟位于 APB1 总线 */
#define PIN_PCA9685_GPIO_CLOCK		RCC_APB2Periph_GPIOB /* PB10 和 PB11 的 GPIO 时钟位于 APB2 总线 */
#define PIN_PCA9685_I2C			I2C2 /* 选择 STM32F103 的第二个硬件 I2C 外设 */
#define PIN_PCA9685_PORT		GPIOB /* SCL 和 SDA 都使用 GPIOB 端口 */
#define PIN_PCA9685_SCL			GPIO_Pin_10 /* PB10 配置为硬件 I2C2_SCL，接驱动板 SCL */
#define PIN_PCA9685_SDA			GPIO_Pin_11 /* PB11 配置为硬件 I2C2_SDA，接驱动板 SDA */
/*步进电机：旋转轴 PB12、PB13；滑轨 PB14、PB15*/
#define PIN_MOTOR_CLOCK		RCC_APB2Periph_GPIOB /* 旋转轴和滑轨的 GPIO 时钟都在 APB2 */
#define PIN_MOTOR_PORT		GPIOB /* 四个步进脉冲和方向引脚都使用 GPIOB */
#define PIN_ROTATE_STEP		GPIO_Pin_12 /* PB12 输出旋转电机的步进脉冲 */
#define PIN_ROTATE_DIR		GPIO_Pin_13 /* PB13 控制旋转电机的旋转方向 */
#define PIN_SLIDE_STEP		GPIO_Pin_14 /* PB14 输出滑轨电机的步进脉冲 */
#define PIN_SLIDE_DIR		GPIO_Pin_15 /* PB15 控制滑轨电机的滑行方向 */
#endif /* __PIN_H 结束 */
