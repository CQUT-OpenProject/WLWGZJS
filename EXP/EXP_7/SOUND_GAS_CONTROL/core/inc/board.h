#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stdint.h>

void board_init(void);
void board_tick_isr(void);
uint32_t board_millis(void);
bool board_sound(void);
bool board_gas(void);
void board_set_relay(bool on);
void board_write(const char *text);
void board_write_u32(uint32_t value);

#endif
