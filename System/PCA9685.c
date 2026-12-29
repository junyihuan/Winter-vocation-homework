#include "stm32f10x.h" /* 使用 STM32F10x 标准外设库的类型和函数声明 */
#include "Pin.h" /* 使用工程统一的接线和端口定义 */
#include "PCA9685_Reg.h" /* 使用 PCA9685 寄存器地址和参数定义 */
#include "PCA9685.h" /* 声明本文件实现的公开函数 */
#define PCA9685_I2C_TIMEOUT 100000UL /* I2C 等待事件的最大轮询次数，防止总线异常时死等 */
#define PCA9685_WRITE_RETRY 3U /* I2C 发送失败后的最多尝试次数，含第一次 */
#define PCA9685_OSC_WAIT 12000UL /* 退出睡眠后的振荡器等待循环次数，约 1 毫秒量级 */
#define PCA9685_BIT_DELAY 100U /* 软件总线恢复时每个半周期的延时循环次数 */
/**
  * 函    数：配置 PCA9685 使用的 I2C2 引脚
  * 参    数：无
  * 返 回 值：无
  * 注意事项：PB10 是 SCL、PB11 是 SDA；开漏引脚需要总线上有上拉电阻
  */
static void PCA9685_I2cGpioInit(void) /* 函数定义 */
{ /* 语句块开始 */
	GPIO_InitTypeDef GPIO_InitStructure; /* 定义 GPIO 初始化结构体，局部变量 */
	/*开时钟*/ RCC_APB1PeriphClockCmd(PIN_PCA9685_I2C_CLOCK, ENABLE); /* 开启 I2C2 所在的 APB1 总线时钟 */
	/*开时钟*/ RCC_APB2PeriphClockCmd(PIN_PCA9685_GPIO_CLOCK, ENABLE); /* 开启 GPIOB 所在的 APB2 总线时钟 */
	/*GPIO初始化*/ GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD; /* 复用开漏模式，把引脚交给 I2C2 控制 */
	/*GPIO初始化*/ GPIO_InitStructure.GPIO_Pin = PIN_PCA9685_SCL | PIN_PCA9685_SDA; /* 选中 PB10 和 PB11 两个引脚 */
	/*GPIO初始化*/ GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; /* 设置 GPIO 翻转速度为 50 MHz */
	/*GPIO初始化*/ GPIO_Init(PIN_PCA9685_PORT, &GPIO_InitStructure); /* 把结构体参数写入 GPIOB 的 PB10、PB11 */
} /* 语句块结束 */
/**
  * 函    数：配置 I2C2 并使用 100 kHz 速率
  * 参    数：无
  * 返 回 值：无
  * 注意事项：地址位固定为 7 位，只使用主机模式，不需要从机中断
  */
static void PCA9685_I2cApplyConfig(void) /* 函数定义 */
{ /* 语句块开始 */
	I2C_InitTypeDef I2C_InitStructure; /* 定义 I2C 初始化结构体，局部变量 */
	/*I2C初始化*/ I2C_InitStructure.I2C_Mode = I2C_Mode_I2C; /* 选择普通 I2C 通信模式 */
	/*I2C初始化*/ I2C_InitStructure.I2C_ClockSpeed = 100000; /* 设置 I2C 时钟为 100 kHz 标准模式 */
	/*I2C初始化*/ I2C_InitStructure.I2C_DutyCycle = I2C_DutyCycle_2; /* 标准模式只使用占空比 2 的合法取值 */
	/*I2C初始化*/ I2C_InitStructure.I2C_Ack = I2C_Ack_Enable; /* 打开接收应答，便于读寄存器 */
	/*I2C初始化*/ I2C_InitStructure.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit; /* 设置自身地址为 7 位寻址 */
	/*I2C初始化*/ I2C_InitStructure.I2C_OwnAddress1 = 0x00; /* 本机只当主机，自身地址不会被使用 */
	/*I2C初始化*/ I2C_Init(PIN_PCA9685_I2C, &I2C_InitStructure); /* 把结构体参数写入 I2C2 */
	/*I2C初始化*/ I2C_Cmd(PIN_PCA9685_I2C, ENABLE); /* 打开 I2C2 外设使其可以发送波形 */
} /* 语句块结束 */
/**
  * 函    数：在软件恢复总线时产生短延时
  * 参    数：无
  * 返 回 值：无
  * 注意事项：只用于 I2C 总线恢复的 SCL 时钟，不用于精确计时
  */
static void PCA9685_BitDelay(void) /* 函数定义 */
{ /* 语句块开始 */
	volatile uint32_t Count = PCA9685_BIT_DELAY; /* 定义延时计数器，volatile 防止被编译器优化掉 */
	while (Count > 0U) /* 循环递减直到计数器为 0 */
	{ /* 语句块开始 */
		Count--; /* 每次循环让计数器减 1 */
	} /* 语句块结束 */
} /* 语句块结束 */
/**
  * 函    数：软件复位 I2C2 并释放被从机卡住的 SDA 总线
  * 参    数：无
  * 返 回 值：无
  * 注意事项：主机向 SCL 发送 9 个时钟，再发出 STOP，最后重新配置为 I2C 引脚
  */
static void PCA9685_I2cBusRecover(void) /* 函数定义 */
{ /* 语句块开始 */
	uint8_t Index; /* 定义循环变量，记录已经补发的时钟个数 */
	GPIO_InitTypeDef GPIO_InitStructure; /* 定义 GPIO 初始化结构体，局部变量 */
	I2C_Cmd(PIN_PCA9685_I2C, DISABLE); /* 关闭 I2C2，改用普通 GPIO 手动控制 SCL 和 SDA */
	I2C_SoftwareResetCmd(PIN_PCA9685_I2C, ENABLE); /* 触发 I2C2 软件复位，清空内部状态机 */
	I2C_SoftwareResetCmd(PIN_PCA9685_I2C, DISABLE); /* 结束软件复位，为重新初始化做准备 */
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD; /* 临时改为开漏输出，便于手动拉低和释放总线 */
	GPIO_InitStructure.GPIO_Pin = PIN_PCA9685_SCL | PIN_PCA9685_SDA; /* 同时选中 SCL 和 SDA 两条线 */
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; /* 设置 GPIO 翻转速度为 50 MHz */
	GPIO_Init(PIN_PCA9685_PORT, &GPIO_InitStructure); /* 把 PB10、PB11 改成手动开漏输出 */
	GPIO_SetBits(PIN_PCA9685_PORT, PIN_PCA9685_SCL | PIN_PCA9685_SDA); /* 释放两条线，由上拉电阻保持高电平 */
	PCA9685_BitDelay(); /* 等待总线稳定在高电平 */
	for (Index = 0U; Index < 9U; Index++) /* 最多补发 9 个 SCL 时钟，让从机释放 SDA */
	{ /* 语句块开始 */
		GPIO_ResetBits(PIN_PCA9685_PORT, PIN_PCA9685_SCL); /* 拉低 SCL，形成时钟低电平 */
		PCA9685_BitDelay(); /* 保持低电平半个周期 */
		GPIO_SetBits(PIN_PCA9685_PORT, PIN_PCA9685_SCL); /* 释放 SCL，形成时钟上升沿 */
		PCA9685_BitDelay(); /* 保持高电平半个周期 */
	} /* 语句块结束 */
	GPIO_ResetBits(PIN_PCA9685_PORT, PIN_PCA9685_SDA); /* 在 SCL 高电平时拉低 SDA，准备形成 STOP 条件 */
	PCA9685_BitDelay(); /* 保持 STOP 建立时间 */
	GPIO_SetBits(PIN_PCA9685_PORT, PIN_PCA9685_SCL); /* 释放 SCL，准备让 SDA 上升 */
	PCA9685_BitDelay(); /* 等待 SCL 稳定为高电平 */
	GPIO_SetBits(PIN_PCA9685_PORT, PIN_PCA9685_SDA); /* SCL 高时释放 SDA，产生 STOP 条件 */
	PCA9685_BitDelay(); /* 等待 STOP 完成 */
	PCA9685_I2cGpioInit(); /* 把 PB10、PB11 恢复成 I2C2 的复用开漏引脚 */
	PCA9685_I2cApplyConfig(); /* 重新初始化并打开 I2C2，准备下一次发送 */
} /* 语句块结束 */
/**
  * 函    数：等待 I2C2 的指定事件标志出现
  * 参    数：Event 是标准外设库定义的 I2C 事件宏
  * 返 回 值：1 表示事件成功出现，0 表示等待超过最大轮询次数
  * 注意事项：用固定次数超时代替阻塞死等，总线断开时不会卡住整个程序
  */
static uint8_t PCA9685_WaitEvent(uint32_t Event) /* 函数定义 */
{ /* 语句块开始 */
	uint32_t Timeout = PCA9685_I2C_TIMEOUT; /* 设置本次等待的剩余轮询次数 */
	while (I2C_CheckEvent(PIN_PCA9685_I2C, Event) != SUCCESS) /* 事件还未出现就继续检查 */
	{ /* 语句块开始 */
		if (Timeout == 0U) /* 剩余轮询次数已经用完 */
		{ /* 语句块开始 */
			return 0U; /* 返回失败，让调用者走到 STOP 并重试 */
		} /* 语句块结束 */
		Timeout--; /* 每轮询一次减 1，形成有限等待时间 */
	} /* 语句块结束 */
	return 1U; /* 检测到事件，返回成功 */
} /* 语句块结束 */
/**
  * 函    数：发送“寄存器地址加若干连续数据”的原始 I2C 写帧
  * 参    数：RegisterAddress 是首寄存器地址；Data 是数据指针；Length 是要发送的字节数
  * 返 回 值：1 表示发送结束且产生 STOP，0 表示过程中应答或超时失败
  * 注意事项：本函数不重试、不恢复总线，由上层决定恢复时机；依赖 MODE1.AI 已打开
  */
static uint8_t PCA9685_WriteRegsRaw(uint8_t RegisterAddress, const uint8_t *Data, uint8_t Length) /* 函数定义 */
{ /* 语句块开始 */
	uint8_t Index; /* 定义循环变量，依次发送 Data 中的每一个字节 */
	if (Length == 0U) /* 没有数据字节就没有必要启动传输 */
	{ /* 语句块开始 */
		return 0U; /* 空数据视为失败，避免只发寄存器地址 */
	} /* 语句块结束 */
	I2C_GenerateSTART(PIN_PCA9685_I2C, ENABLE); /* 主机发送 START，占用 I2C 总线 */
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT) == 0U) /* 等 START 发送完成事件 */
	{ /* 语句块开始 */
		goto fail; /* 等待失败则跳到统一收尾 */
	} /* 语句块结束 */
	I2C_Send7bitAddress(PIN_PCA9685_I2C, PCA9685_ADDRESS, I2C_Direction_Transmitter); /* 发送 7 位地址并指定为写方向 */
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) == 0U) /* 等地址发送并被从机应答 */
	{ /* 语句块开始 */
		goto fail; /* 无人应答或超时就进入失败收尾 */
	} /* 语句块结束 */
	I2C_SendData(PIN_PCA9685_I2C, RegisterAddress); /* 发送要写入的首个寄存器地址 */
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_BYTE_TRANSMITTED) == 0U) /* 等寄存器地址完全移出并收到应答 */
	{ /* 语句块开始 */
		goto fail; /* 发送失败则进入失败收尾 */
	} /* 语句块结束 */
	for (Index = 0U; Index < Length; Index++) /* 从首寄存器开始逐个发送数据字节 */
	{ /* 语句块开始 */
		I2C_SendData(PIN_PCA9685_I2C, Data[Index]); /* 把第 Index 个数据写入发送寄存器 */
		if (PCA9685_WaitEvent(I2C_EVENT_MASTER_BYTE_TRANSMITTED) == 0U) /* 等该字节发送完并确认从机应答 */
		{ /* 语句块开始 */
			goto fail; /* 某字节失败则停止本次发送 */
		} /* 语句块结束 */
	} /* 语句块结束 */
	I2C_GenerateSTOP(PIN_PCA9685_I2C, ENABLE); /* 所有字节发送完成，主机释放总线 */
	return 1U; /* 返回成功 */
fail: /* 所有失败分支在这里统一释放总线 */
	I2C_GenerateSTOP(PIN_PCA9685_I2C, ENABLE); /* 失败时也要产生 STOP，避免总线一直被占用 */
	return 0U; /* 返回发送失败 */
} /* 语句块结束 */
/**
  * 函    数：读取一个寄存器的原始 I2C 帧
  * 参    数：RegisterAddress 是要读取的寄存器地址；Data 是指向结果变量的指针
  * 返 回 值：1 表示读取成功，0 表示应答或等待事件超时
  * 注意事项：本函数不重试、不恢复总线；读取前先发寄存器地址，再用重复 START 切到接收方向
  */
static uint8_t PCA9685_ReadRegRaw(uint8_t RegisterAddress, uint8_t *Data) /* 函数定义 */
{ /* 语句块开始 */
	I2C_GenerateSTART(PIN_PCA9685_I2C, ENABLE); /* 发起第一次 START，开始写寄存器地址 */
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT) == 0U) /* 等 START 完成 */
	{ /* 语句块开始 */
		goto fail; /* 失败则释放总线 */
	} /* 语句块结束 */
	I2C_Send7bitAddress(PIN_PCA9685_I2C, PCA9685_ADDRESS, I2C_Direction_Transmitter); /* 以写方向发送从机地址 */
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) == 0U) /* 等地址被应答 */
	{ /* 语句块开始 */
		goto fail; /* 失败则释放总线 */
	} /* 语句块结束 */
	I2C_SendData(PIN_PCA9685_I2C, RegisterAddress); /* 把要读取的寄存器地址发给 PCA9685 */
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_BYTE_TRANSMITTED) == 0U) /* 等寄存器地址发送完成 */
	{ /* 语句块开始 */
		goto fail; /* 失败则释放总线 */
	} /* 语句块结束 */
	I2C_GenerateSTART(PIN_PCA9685_I2C, ENABLE); /* 不发 STOP，直接发重复 START 切换为读方向 */
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT) == 0U) /* 等重复 START 完成 */
	{ /* 语句块开始 */
		goto fail; /* 失败则释放总线 */
	} /* 语句块结束 */
	I2C_Send7bitAddress(PIN_PCA9685_I2C, PCA9685_ADDRESS, I2C_Direction_Receiver); /* 以读方向发送从机地址 */
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED) == 0U) /* 等地址被应答并进入接收模式 */
	{ /* 语句块开始 */
		goto fail; /* 失败则释放总线 */
	} /* 语句块结束 */
	I2C_AcknowledgeConfig(PIN_PCA9685_I2C, DISABLE); /* 只读一个字节，关闭 ACK 让主机回 NACK */
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_BYTE_RECEIVED) == 0U) /* 等一个字节的数据到达接收寄存器 */
	{ /* 语句块开始 */
		goto fail; /* 失败则释放总线 */
	} /* 语句块结束 */
	*Data = I2C_ReceiveData(PIN_PCA9685_I2C); /* 取出接收到的 8 位数据并写到调用者变量 */
	I2C_GenerateSTOP(PIN_PCA9685_I2C, ENABLE); /* 发送 STOP，结束这次读传输 */
	I2C_AcknowledgeConfig(PIN_PCA9685_I2C, ENABLE); /* 恢复 ACK，确保后续发送和读取正常 */
	return 1U; /* 返回读取成功 */
fail: /* 所有失败分支在这里统一恢复总线状态 */
	I2C_GenerateSTOP(PIN_PCA9685_I2C, ENABLE); /* 发送 STOP 释放总线 */
	I2C_AcknowledgeConfig(PIN_PCA9685_I2C, ENABLE); /* 恢复 ACK 设置 */
	return 0U; /* 返回读取失败 */
} /* 语句块结束 */
/**
  * 函    数：带总线恢复和重试的寄存器写入
  * 参    数：RegisterAddress 是首寄存器地址；Data 是数据缓冲区；Length 是要写入的字节数
  * 返 回 值：1 表示某次尝试成功，0 表示全部尝试失败
  * 注意事项：每次失败后恢复 I2C2，再重试，避免一次扰动直接让初始化失败
  */
static uint8_t PCA9685_WriteRegisters(uint8_t RegisterAddress, const uint8_t *Data, uint8_t Length) /* 函数定义 */
{ /* 语句块开始 */
	uint8_t Attempt; /* 定义发送尝试序号 */
	for (Attempt = 0U; Attempt < PCA9685_WRITE_RETRY; Attempt++) /* 最多尝试 PCA9685_WRITE_RETRY 次 */
	{ /* 语句块开始 */
		if (PCA9685_WriteRegsRaw(RegisterAddress, Data, Length) != 0U) /* 尝试发送并检查是否成功 */
		{ /* 语句块开始 */
			return 1U; /* 任意一次成功就结束重试 */
		} /* 语句块结束 */
		PCA9685_I2cBusRecover(); /* 本次失败后软件恢复总线，为下一次尝试做准备 */
	} /* 语句块结束 */
	return 0U; /* 所有尝试均失败，返回失败 */
} /* 语句块结束 */
/**
  * 函    数：初始化 I2C2 并把 PCA9685 设置成 50 Hz PWM 模式
  * 参    数：无
  * 返 回 值：无
  * 注意事项：上电后先进入睡眠写预分频值，再退出睡眠并恢复自动递增；内部振荡器典型值 25 MHz
  */
void PCA9685_Init(void) /* 函数定义 */
{ /* 语句块开始 */
	uint8_t Mode1Value; /* 保存从 PCA9685 读回的 MODE1 初值 */
	uint8_t PrescaleValue; /* 保存最终写入预分频寄存器的值 */
	uint32_t PrescaleCalculation; /* 计算预分频值时使用 32 位变量避免溢出 */
	uint32_t WaitCount; /* 退出睡眠后用于等待振荡器稳定的循环变量 */
	PCA9685_I2cGpioInit(); /* 配置 PB10/PB11 为 I2C2 引脚 */
	PCA9685_I2cApplyConfig(); /* 设置 I2C2 为 100 kHz 主机并启用 */
	Mode1Value = PCA9685_ReadReg(PCA9685_MODE1); /* 读回当前模式，保留原本不需要改动的位 */
	/*公式：预分频值=向下取整(25 MHz/(4096×50 Hz))-1，结果为 121*/
	PrescaleCalculation = PCA9685_OSC_FREQ_HZ / (PCA9685_COUNTS * PCA9685_SERVO_FREQ_HZ); /* 计算 4096 个刻度、50 Hz 时的分频系数，25e6/204800 取整数 122 */
	PrescaleCalculation -= 1UL; /* 预分频寄存器实际写入“分频系数减 1”，得到 121 */
	PrescaleValue = (uint8_t)PrescaleCalculation; /* 寄存器只有 8 位，转换前结果约为 121 */
	Mode1Value &= (uint8_t)(~PCA9685_MODE1_RESTART); /* 清除 RESTART 位，准备进入睡眠 */
	Mode1Value |= PCA9685_MODE1_SLEEP; /* 置 SLEEP 位，允许修改 PRE_SCALE */
	PCA9685_WriteReg(PCA9685_MODE1, Mode1Value); /* 进入睡眠并保持原模式的其他配置 */
	PCA9685_WriteReg(PCA9685_PRE_SCALE, PrescaleValue); /* 写入 50 Hz 对应的预分频值 121 */
	PCA9685_WriteReg(PCA9685_MODE1, PCA9685_MODE1_AI | PCA9685_MODE1_ALLCALL); /* 退出睡眠并打开地址自动递增 */
	for (WaitCount = 0U; WaitCount < PCA9685_OSC_WAIT; WaitCount++) /* 空循环等待内部振荡器重新稳定 */
	{ /* 语句块开始 */
	} /* 语句块结束 */
	PCA9685_WriteReg(PCA9685_MODE2, PCA9685_MODE2_OUTDRV); /* 设置输出级为推挽，适合驱动舵机信号 */
	PCA9685_WriteReg(PCA9685_MODE1, PCA9685_MODE1_RESTART | PCA9685_MODE1_AI | PCA9685_MODE1_ALLCALL); /* 重启 PWM 输出并恢复自动递增 */
} /* 语句块结束 */
/**
  * 函    数：读取 PCA9685 的一个寄存器，失败时重试
  * 参    数：RegisterAddress 是要读取的寄存器地址
  * 返 回 值：读到的 8 位值；3 次都失败返回 0xFF
  * 注意事项：每次失败后恢复总线；0xFF 也可能是真实数据，不能只靠它判断通信成功
  */
uint8_t PCA9685_ReadReg(uint8_t RegisterAddress) /* 函数定义 */
{ /* 语句块开始 */
	uint8_t Data = 0xFFU; /* 默认值设为 0xFF，用于表示尚未读到有效数据 */
	uint8_t Attempt; /* 定义读取尝试序号 */
	for (Attempt = 0U; Attempt < PCA9685_WRITE_RETRY; Attempt++) /* 最多尝试 3 次 */
	{ /* 语句块开始 */
		if (PCA9685_ReadRegRaw(RegisterAddress, &Data) != 0U) /* 尝试读取一个字节 */
		{ /* 语句块开始 */
			return Data; /* 读取成功就返回实际寄存器的值 */
		} /* 语句块结束 */
		PCA9685_I2cBusRecover(); /* 读取失败后恢复 I2C2 总线 */
	} /* 语句块结束 */
	return 0xFFU; /* 全部失败返回 0xFF */
} /* 语句块结束 */
/**
  * 函    数：写入 PCA9685 的一个寄存器，失败时重试
  * 参    数：RegisterAddress 是要写入的寄存器地址，Data 是要写入的值
  * 返 回 值：1 表示写入成功，0 表示 3 次都失败
  * 注意事项：写单寄存器与写多字节共用同一套重试和总线恢复逻辑
  */
uint8_t PCA9685_WriteReg(uint8_t RegisterAddress, uint8_t Data) /* 函数定义 */
{ /* 语句块开始 */
	uint8_t Buffer[1]; /* 定义单字节缓冲区，用来传给统一的写函数 */
	Buffer[0] = Data; /* 把待写值放入缓冲区 */
	return PCA9685_WriteRegisters(RegisterAddress, Buffer, 1U); /* 发送首寄存器地址和一个数据字节 */
} /* 语句块结束 */
/**
  * 函    数：设置指定通道的 12 位 PWM 上升沿和下降沿
  * 参    数：Channel 是通道 0 到 15；OnCount 是上升沿计数值；OffCount 是下降沿计数值
  * 返 回 值：无
  * 注意事项：PCA9685 每路有 ON、OFF 两组各 12 位计数；本函数发送 ON_L、ON_H、OFF_L、OFF_H 四个字节
  */
void PCA9685_SetPWM(uint8_t Channel, uint16_t OnCount, uint16_t OffCount) /* 函数定义 */
{ /* 语句块开始 */
	uint8_t Buffer[4]; /* 定义 4 字节缓冲区，对应通道 ON/OFF 的 4 个寄存器 */
	uint8_t BaseRegister; /* 保存该通道 ON_L 寄存器的起始地址 */
	if (Channel >= PCA9685_CHANNEL_COUNT) /* 检查通道是否超出 0 到 15 */
	{ /* 语句块开始 */
		return; /* 非法通道直接返回，避免写到其他通道或控制寄存器 */
	} /* 语句块结束 */
	OnCount &= 0x0FFFU; /* 只保留 ON 计数的低 12 位 */
	OffCount &= 0x0FFFU; /* 只保留 OFF 计数的低 12 位 */
	BaseRegister = (uint8_t)(PCA9685_LED0_ON_L + Channel * 4U); /* 每路占 4 个连续寄存器，计算该路起始地址 */
	Buffer[0] = (uint8_t)(OnCount & 0x00FFU); /* 写入 ON 的低 8 位 */
	Buffer[1] = (uint8_t)((OnCount >> 8) & 0x000FU); /* 写入 ON 的高 4 位 */
	Buffer[2] = (uint8_t)(OffCount & 0x00FFU); /* 写入 OFF 的低 8 位 */
	Buffer[3] = (uint8_t)((OffCount >> 8) & 0x000FU); /* 写入 OFF 的高 4 位 */
	PCA9685_WriteRegisters(BaseRegister, Buffer, 4U); /* 地址自动加 1，连续写入该通道的 4 个寄存器 */
} /* 语句块结束 */
/**
  * 函    数：把舵机脉宽换算成 PCA9685 的 12 位 OFF 计数值
  * 参    数：Channel 是通道号；PulseUs 是目标高电平脉宽，单位微秒
  * 返 回 值：无
  * 注意事项：使用 50 Hz 即 20000 微秒周期，PulseUs 被限制在 500 到 2500 微秒
  */
void PCA9685_SetServoUs(uint8_t Channel, uint16_t PulseUs) /* 函数定义 */
{ /* 语句块开始 */
	uint32_t PeriodUs; /* 保存一个 PWM 周期的微秒数 */
	uint32_t OffCount; /* 保存换算出来的下降沿计数值 */
	PeriodUs = 1000000UL / PCA9685_SERVO_FREQ_HZ; /* 1 秒等于 1000000 微秒，算出 50 Hz 的周期 */
	if (PulseUs < PCA9685_SERVO_MIN_US) /* 脉宽小于 500 微秒时限制到最小值 */
	{ /* 语句块开始 */
		PulseUs = PCA9685_SERVO_MIN_US; /* 保存最小合法脉宽 */
	} /* 语句块结束 */
	if (PulseUs > PCA9685_SERVO_MAX_US) /* 脉宽大于 2500 微秒时限制到最大值 */
	{ /* 语句块开始 */
		PulseUs = PCA9685_SERVO_MAX_US; /* 保存最大合法脉宽 */
	} /* 语句块结束 */
	OffCount = ((uint32_t)PulseUs * PCA9685_COUNTS) / PeriodUs; /* 把微秒脉宽线性换算成 4096 刻度的 OFF 计数 */
	if (OffCount >= PCA9685_COUNTS) /* 极端情况下计数值不能超过 12 位满量程 */
	{ /* 语句块开始 */
		OffCount = PCA9685_COUNTS - 1UL; /* 将计数值限制为 4095 */
	} /* 语句块结束 */
	PCA9685_SetPWM(Channel, 0U, (uint16_t)OffCount); /* ON=0，OFF=换算值，让每周期从起点输出高电平 */
} /* 语句块结束 */
/**
  * 函    数：把 0 到 180 度角度换算成舵机 PWM 并输出到指定通道
  * 参    数：Channel 是通道号；Angle 是目标角度
  * 返 回 值：无
  * 注意事项：角度超过 180 度会被限制到 180 度；映射为 0 度 102、180 度 512 个计数
  */
void PCA9685_SetServoAngle(uint8_t Channel, uint8_t Angle) /* 函数定义 */
{ /* 语句块开始 */
	uint32_t OffCount; /* 保存角度换算出来的下降沿计数值 */
	if (Angle > 180U) /* 角度超过 180 度时按 180 度处理 */
	{ /* 语句块开始 */
		Angle = 180U; /* 限制到最大逻辑角度 */
	} /* 语句块结束 */
	OffCount = (uint32_t)PCA9685_SERVO_MIN_COUNT; /* 从 0 度对应的最小计数值开始计算 */
	OffCount += ((uint32_t)(PCA9685_SERVO_MAX_COUNT - PCA9685_SERVO_MIN_COUNT) * Angle) / 180UL; /* 按 0 到 180 度线性增加计数值 */
	PCA9685_SetPWM(Channel, 0U, (uint16_t)OffCount); /* 把换算结果写进指定通道的 OFF 寄存器 */
} /* 语句块结束 */
