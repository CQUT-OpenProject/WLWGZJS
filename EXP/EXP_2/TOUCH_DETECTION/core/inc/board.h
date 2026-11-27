#ifndef BOARD_H
#define BOARD_H
#include <stdbool.h>
#include <stdint.h>
void board_init(void);
void board_tick_isr(void);
uint32_t board_millis(void);
bool board_touch(void);
void board_set_led0(bool on);
void board_write(const char *text);
void board_wait(void);
#endif
