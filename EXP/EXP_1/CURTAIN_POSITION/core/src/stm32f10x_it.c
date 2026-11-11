#include "board.h"

/* 每 1ms 进一次，只给毫秒计数加一。 */
void SysTick_Handler(void)
{
    board_tick_isr();
}
