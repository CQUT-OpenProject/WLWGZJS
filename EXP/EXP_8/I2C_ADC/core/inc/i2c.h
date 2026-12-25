#ifndef I2C_H
#define I2C_H

#include <stdbool.h>

bool I2C_Start(void);
void I2C_Stop(void);
bool I2C_CheckACK(void);
void I2C_GenerateACK(void);
void I2C_GenerateNACK(void);
void I2C_SendByte(unsigned char dat);
unsigned char I2C_ReceiveByte(void);

#endif
