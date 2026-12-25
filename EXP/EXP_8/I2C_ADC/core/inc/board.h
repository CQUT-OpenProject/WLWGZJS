#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stdint.h>

void board_init(void);
void board_tick_isr(void);
uint32_t board_millis(void);
uint16_t board_micros(void);
void board_delay_us(uint16_t us);
void board_delay_ms(uint32_t ms);
void board_set_leds(bool on);
void board_scl(bool release);
void board_sda(bool release);
bool board_read_sda(void);
bool board_read_scl(void);
void board_write(const char *text);
void board_write_u32(uint32_t value);
void board_wait(void);

#endif
