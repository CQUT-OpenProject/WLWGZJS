#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stdint.h>

/* 一次读到的左右两个传感器电平，1 表示引脚是高电平。 */
typedef struct {
    bool left_high;
    bool right_high;
} BoardSensorLevels;

void board_init(void);
uint32_t board_millis(void);
void board_tick_isr(void);
BoardSensorLevels board_read_sensor_levels(void);
void board_usart1_write_str(const char *text);
void board_wait_for_interrupt(void);

#endif
