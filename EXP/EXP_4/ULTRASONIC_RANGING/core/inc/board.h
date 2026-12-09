#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stdint.h>

void board_init(void);
void board_tick_isr(void);
uint32_t board_millis(void);
uint16_t board_micros(void);
void board_set_trig(bool high);
bool board_echo_high(void);
void board_write(const char *text);
void board_write_u32(uint32_t value);
void board_wait(void);

#endif
