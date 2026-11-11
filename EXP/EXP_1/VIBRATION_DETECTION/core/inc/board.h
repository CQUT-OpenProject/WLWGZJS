#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>
#include <stdint.h>

void board_init(void);
void board_tick_isr(void);
void board_vibration_exti_isr(void);

/* 关中断后同时取出当前时间和振动结果，避免读到一半被打断。 */
bool board_vibration_active(uint32_t *sample_ms);
void board_usart1_write_str(const char *text);
void board_wait_for_interrupt(void);

#endif
