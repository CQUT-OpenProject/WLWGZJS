#include "pcf8591.h"
#include "i2c.h"

#define WRITE_ADDRESS 0x90U
#define READ_ADDRESS 0x91U
#define AIN0_AUTO_INCREMENT 0x04U

static bool send_checked(uint8_t value)
{
    I2C_SendByte(value);
    return I2C_CheckACK();
}

bool pcf8591_read(AdcSample *sample)
{
    if (!I2C_Start() || !send_checked(WRITE_ADDRESS) ||
        !send_checked(AIN0_AUTO_INCREMENT) || !I2C_Start() ||
        !send_checked(READ_ADDRESS)) {
        I2C_Stop();
        return false;
    }

    /* 首字节是上次转换结果，随后依次读取 AIN0 和 AIN1。 */
    I2C_ReceiveByte();
    I2C_GenerateACK();
    sample->light = I2C_ReceiveByte();
    I2C_GenerateACK();
    sample->thermal = I2C_ReceiveByte();
    I2C_GenerateNACK();
    I2C_Stop();
    return true;
}
