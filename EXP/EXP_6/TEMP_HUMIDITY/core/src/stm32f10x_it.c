#include "board.h"

void SysTick_Handler(void)
{
    board_tick_isr();
}
