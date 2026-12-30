#ifndef __PCA9685_H
#define __PCA9685_H

void PCA9685_Init(void);
uint8_t PCA9685_ReadReg(uint8_t RegisterAddress);
uint8_t PCA9685_WriteReg(uint8_t RegisterAddress, uint8_t Data);
void PCA9685_SetPWM(uint8_t Channel, uint16_t OnCount, uint16_t OffCount);
void PCA9685_SetServoUs(uint8_t Channel, uint16_t PulseUs);
void PCA9685_SetServoAngle(uint8_t Channel, uint8_t Angle);

#endif
