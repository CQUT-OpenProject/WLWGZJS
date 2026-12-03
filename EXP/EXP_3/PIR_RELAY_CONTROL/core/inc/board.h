#ifndef BOARD_H
#define BOARD_H
#include <stdbool.h>
#include <stdint.h>

void board_init(void);
void board_tick_isr(void);
void board_usart1_isr(void);
uint32_t board_millis(void);
bool board_pir(void);
bool board_key0(void);
void board_set_relay(bool on);
void board_set_led0(bool on);
bool board_read_char(char *out);
void board_write(const char *text);
void board_write_u32(uint32_t value);
void board_wait(void);
#endif
