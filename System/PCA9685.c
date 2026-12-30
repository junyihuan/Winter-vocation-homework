#include "stm32f10x.h"
#include "Pin.h"
#include "PCA9685_Reg.h"
#include "PCA9685.h"

#define PCA9685_I2C_TIMEOUT 100000UL
#define PCA9685_WRITE_RETRY 3U
#define PCA9685_OSC_WAIT 12000UL
#define PCA9685_BIT_DELAY 100U

static void PCA9685_I2cGpioInit(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB1PeriphClockCmd(PIN_PCA9685_I2C_CLOCK, ENABLE);
	RCC_APB2PeriphClockCmd(PIN_PCA9685_GPIO_CLOCK, ENABLE);
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;
	GPIO_InitStructure.GPIO_Pin = PIN_PCA9685_SCL | PIN_PCA9685_SDA;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(PIN_PCA9685_PORT, &GPIO_InitStructure);
}

static void PCA9685_I2cApplyConfig(void)
{
	I2C_InitTypeDef I2C_InitStructure;
	I2C_InitStructure.I2C_Mode = I2C_Mode_I2C;
	I2C_InitStructure.I2C_ClockSpeed = 100000;
	I2C_InitStructure.I2C_DutyCycle = I2C_DutyCycle_2;
	I2C_InitStructure.I2C_Ack = I2C_Ack_Enable;
	I2C_InitStructure.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
	I2C_InitStructure.I2C_OwnAddress1 = 0x00;
	I2C_Init(PIN_PCA9685_I2C, &I2C_InitStructure);
	I2C_Cmd(PIN_PCA9685_I2C, ENABLE);
}

static void PCA9685_BitDelay(void)
{
	volatile uint32_t Count = PCA9685_BIT_DELAY;
	while (Count > 0U)
	{
		Count--;
	}
}

static void PCA9685_I2cBusRecover(void)
{
	uint8_t Index;
	GPIO_InitTypeDef GPIO_InitStructure;

	/* 9 个 SCL 时钟让从机释放 SDA，再发 STOP 恢复总线 */
	I2C_Cmd(PIN_PCA9685_I2C, DISABLE);
	I2C_SoftwareResetCmd(PIN_PCA9685_I2C, ENABLE);
	I2C_SoftwareResetCmd(PIN_PCA9685_I2C, DISABLE);
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
	GPIO_InitStructure.GPIO_Pin = PIN_PCA9685_SCL | PIN_PCA9685_SDA;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(PIN_PCA9685_PORT, &GPIO_InitStructure);
	GPIO_SetBits(PIN_PCA9685_PORT, PIN_PCA9685_SCL | PIN_PCA9685_SDA);
	PCA9685_BitDelay();
	for (Index = 0U; Index < 9U; Index++)
	{
		GPIO_ResetBits(PIN_PCA9685_PORT, PIN_PCA9685_SCL);
		PCA9685_BitDelay();
		GPIO_SetBits(PIN_PCA9685_PORT, PIN_PCA9685_SCL);
		PCA9685_BitDelay();
	}
	GPIO_ResetBits(PIN_PCA9685_PORT, PIN_PCA9685_SDA);
	PCA9685_BitDelay();
	GPIO_SetBits(PIN_PCA9685_PORT, PIN_PCA9685_SCL);
	PCA9685_BitDelay();
	GPIO_SetBits(PIN_PCA9685_PORT, PIN_PCA9685_SDA);
	PCA9685_BitDelay();
	PCA9685_I2cGpioInit();
	PCA9685_I2cApplyConfig();
}

static uint8_t PCA9685_WaitEvent(uint32_t Event)
{
	uint32_t Timeout = PCA9685_I2C_TIMEOUT;
	while (I2C_CheckEvent(PIN_PCA9685_I2C, Event) != SUCCESS)
	{
		if (Timeout == 0U)
		{
			return 0U;
		}
		Timeout--;
	}
	return 1U;
}

static uint8_t PCA9685_WriteRegsRaw(uint8_t RegisterAddress, const uint8_t *Data, uint8_t Length)
{
	uint8_t Index;
	if (Length == 0U)
	{
		return 0U;
	}
	I2C_GenerateSTART(PIN_PCA9685_I2C, ENABLE);
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT) == 0U)
	{
		goto fail;
	}
	I2C_Send7bitAddress(PIN_PCA9685_I2C, PCA9685_ADDRESS, I2C_Direction_Transmitter);
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) == 0U)
	{
		goto fail;
	}
	I2C_SendData(PIN_PCA9685_I2C, RegisterAddress);
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_BYTE_TRANSMITTED) == 0U)
	{
		goto fail;
	}
	for (Index = 0U; Index < Length; Index++)
	{
		I2C_SendData(PIN_PCA9685_I2C, Data[Index]);
		if (PCA9685_WaitEvent(I2C_EVENT_MASTER_BYTE_TRANSMITTED) == 0U)
		{
			goto fail;
		}
	}
	I2C_GenerateSTOP(PIN_PCA9685_I2C, ENABLE);
	return 1U;
fail:
	I2C_GenerateSTOP(PIN_PCA9685_I2C, ENABLE);
	return 0U;
}

static uint8_t PCA9685_ReadRegRaw(uint8_t RegisterAddress, uint8_t *Data)
{
	I2C_GenerateSTART(PIN_PCA9685_I2C, ENABLE);
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT) == 0U)
	{
		goto fail;
	}
	I2C_Send7bitAddress(PIN_PCA9685_I2C, PCA9685_ADDRESS, I2C_Direction_Transmitter);
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED) == 0U)
	{
		goto fail;
	}
	I2C_SendData(PIN_PCA9685_I2C, RegisterAddress);
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_BYTE_TRANSMITTED) == 0U)
	{
		goto fail;
	}
	I2C_GenerateSTART(PIN_PCA9685_I2C, ENABLE);
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT) == 0U)
	{
		goto fail;
	}
	I2C_Send7bitAddress(PIN_PCA9685_I2C, PCA9685_ADDRESS, I2C_Direction_Receiver);
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED) == 0U)
	{
		goto fail;
	}
	I2C_AcknowledgeConfig(PIN_PCA9685_I2C, DISABLE);
	if (PCA9685_WaitEvent(I2C_EVENT_MASTER_BYTE_RECEIVED) == 0U)
	{
		goto fail;
	}
	*Data = I2C_ReceiveData(PIN_PCA9685_I2C);
	I2C_GenerateSTOP(PIN_PCA9685_I2C, ENABLE);
	I2C_AcknowledgeConfig(PIN_PCA9685_I2C, ENABLE);
	return 1U;
fail:
	I2C_GenerateSTOP(PIN_PCA9685_I2C, ENABLE);
	I2C_AcknowledgeConfig(PIN_PCA9685_I2C, ENABLE);
	return 0U;
}

static uint8_t PCA9685_WriteRegisters(uint8_t RegisterAddress, const uint8_t *Data, uint8_t Length)
{
	uint8_t Attempt;
	for (Attempt = 0U; Attempt < PCA9685_WRITE_RETRY; Attempt++)
	{
		if (PCA9685_WriteRegsRaw(RegisterAddress, Data, Length) != 0U)
		{
			return 1U;
		}
		PCA9685_I2cBusRecover();
	}
	return 0U;
}

void PCA9685_Init(void)
{
	uint8_t Mode1Value;
	uint8_t PrescaleValue;
	uint32_t PrescaleCalculation;
	uint32_t WaitCount;
	PCA9685_I2cGpioInit();
	PCA9685_I2cApplyConfig();
	Mode1Value = PCA9685_ReadReg(PCA9685_MODE1);

	/* 50 Hz：25 MHz / (4096 × 50) - 1 = 121 */
	PrescaleCalculation = PCA9685_OSC_FREQ_HZ / (PCA9685_COUNTS * PCA9685_SERVO_FREQ_HZ);
	PrescaleCalculation -= 1UL;
	PrescaleValue = (uint8_t)PrescaleCalculation;
	Mode1Value &= (uint8_t)(~PCA9685_MODE1_RESTART);
	Mode1Value |= PCA9685_MODE1_SLEEP;
	PCA9685_WriteReg(PCA9685_MODE1, Mode1Value);
	PCA9685_WriteReg(PCA9685_PRE_SCALE, PrescaleValue);
	PCA9685_WriteReg(PCA9685_MODE1, PCA9685_MODE1_AI | PCA9685_MODE1_ALLCALL);
	for (WaitCount = 0U; WaitCount < PCA9685_OSC_WAIT; WaitCount++)
	{
	}
	PCA9685_WriteReg(PCA9685_MODE2, PCA9685_MODE2_OUTDRV);
	PCA9685_WriteReg(PCA9685_MODE1, PCA9685_MODE1_RESTART | PCA9685_MODE1_AI | PCA9685_MODE1_ALLCALL);
}

uint8_t PCA9685_ReadReg(uint8_t RegisterAddress)
{
	uint8_t Data = 0xFFU;
	uint8_t Attempt;
	for (Attempt = 0U; Attempt < PCA9685_WRITE_RETRY; Attempt++)
	{
		if (PCA9685_ReadRegRaw(RegisterAddress, &Data) != 0U)
		{
			return Data;
		}
		PCA9685_I2cBusRecover();
	}
	return 0xFFU;
}

uint8_t PCA9685_WriteReg(uint8_t RegisterAddress, uint8_t Data)
{
	uint8_t Buffer[1];
	Buffer[0] = Data;
	return PCA9685_WriteRegisters(RegisterAddress, Buffer, 1U);
}

void PCA9685_SetPWM(uint8_t Channel, uint16_t OnCount, uint16_t OffCount)
{
	uint8_t Buffer[4];
	uint8_t BaseRegister;
	if (Channel >= PCA9685_CHANNEL_COUNT)
	{
		return;
	}
	OnCount &= 0x0FFFU;
	OffCount &= 0x0FFFU;
	BaseRegister = (uint8_t)(PCA9685_LED0_ON_L + Channel * 4U);
	Buffer[0] = (uint8_t)(OnCount & 0x00FFU);
	Buffer[1] = (uint8_t)((OnCount >> 8) & 0x000FU);
	Buffer[2] = (uint8_t)(OffCount & 0x00FFU);
	Buffer[3] = (uint8_t)((OffCount >> 8) & 0x000FU);
	PCA9685_WriteRegisters(BaseRegister, Buffer, 4U);
}

void PCA9685_SetServoUs(uint8_t Channel, uint16_t PulseUs)
{
	uint32_t PeriodUs;
	uint32_t OffCount;

	/* 周期 20 ms，把 500~2500 us 脉宽换算为 12 位计数值 */
	PeriodUs = 1000000UL / PCA9685_SERVO_FREQ_HZ;
	if (PulseUs < PCA9685_SERVO_MIN_US)
	{
		PulseUs = PCA9685_SERVO_MIN_US;
	}
	if (PulseUs > PCA9685_SERVO_MAX_US)
	{
		PulseUs = PCA9685_SERVO_MAX_US;
	}
	OffCount = ((uint32_t)PulseUs * PCA9685_COUNTS) / PeriodUs;
	if (OffCount >= PCA9685_COUNTS)
	{
		OffCount = PCA9685_COUNTS - 1UL;
	}
	PCA9685_SetPWM(Channel, 0U, (uint16_t)OffCount);
}

void PCA9685_SetServoAngle(uint8_t Channel, uint8_t Angle)
{
	uint32_t OffCount;

	/* 500~2500 us 对应 0~180 度 */
	if (Angle > 180U)
	{
		Angle = 180U;
	}
	OffCount = (uint32_t)PCA9685_SERVO_MIN_COUNT;
	OffCount += ((uint32_t)(PCA9685_SERVO_MAX_COUNT - PCA9685_SERVO_MIN_COUNT) * Angle) / 180UL;
	PCA9685_SetPWM(Channel, 0U, (uint16_t)OffCount);
}
