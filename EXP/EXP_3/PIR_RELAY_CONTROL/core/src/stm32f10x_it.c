#include "board.h"

void SysTick_Handler(void) { board_tick_isr(); }
void USART1_IRQHandler(void) { board_usart1_isr(); }
