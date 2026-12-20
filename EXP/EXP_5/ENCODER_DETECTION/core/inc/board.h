#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>

void board_init(void);
void board_tick_isr(void);
uint32_t board_millis(void);
uint8_t board_read_encoder_ab(void);
void board_write(const char *text);
void board_write_u32(uint32_t value);
void board_wait(void);

#endif
