#include "board.h"

/* 每 1ms 进一次，只给毫秒计数加一。 */
void SysTick_Handler(void)
{
    board_tick_isr();
}

/* PB5 的外部中断，用来数振动传感器的脉冲。 */
void EXTI9_5_IRQHandler(void)
{
    board_vibration_exti_isr();
}
