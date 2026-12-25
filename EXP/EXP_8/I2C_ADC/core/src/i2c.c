#include "i2c.h"
#include "board.h"

#define HALF_PERIOD_US 8U

static bool clock_bit(bool release_sda)
{
    board_sda(release_sda);
    board_delay_us(HALF_PERIOD_US);
    board_scl(true);
    board_delay_us(HALF_PERIOD_US);
    bool high = board_read_sda();
    board_scl(false);
    return high;
}

bool I2C_Start(void)
{
    board_sda(true);
    board_delay_us(HALF_PERIOD_US);
    board_scl(true);
    board_delay_us(HALF_PERIOD_US);
    if (!board_read_scl() || !board_read_sda()) {
        return false;
    }
    board_sda(false);
    board_delay_us(HALF_PERIOD_US);
    board_scl(false);
    return true;
}

void I2C_Stop(void)
{
    board_sda(false);
    board_delay_us(HALF_PERIOD_US);
    board_scl(true);
    board_delay_us(HALF_PERIOD_US);
    board_sda(true);
    board_delay_us(HALF_PERIOD_US);
}

void I2C_SendByte(unsigned char dat)
{
    for (unsigned bit = 0; bit < 8; ++bit) {
        clock_bit((dat & 0x80U) != 0);
        dat <<= 1;
    }
}

unsigned char I2C_ReceiveByte(void)
{
    unsigned char dat = 0;
    for (unsigned bit = 0; bit < 8; ++bit) {
        dat = (unsigned char)((dat << 1) | clock_bit(true));
    }
    return dat;
}

bool I2C_CheckACK(void)
{
    return !clock_bit(true);
}

void I2C_GenerateACK(void)
{
    clock_bit(false);
}

void I2C_GenerateNACK(void)
{
    clock_bit(true);
}
