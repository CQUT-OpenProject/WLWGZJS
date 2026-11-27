#include "board.h"
#include "stm32f10x.h"

static volatile uint32_t ticks_ms;

void board_init(void)
{
    GPIO_InitTypeDef gpio;
    USART_InitTypeDef uart;
    SystemCoreClockUpdate();
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC |
                           RCC_APB2Periph_USART1, ENABLE);
    /* 雨滴 DO 接 PC9，低电平有效。 */
    gpio.GPIO_Pin = GPIO_Pin_9;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOC, &gpio);
    gpio.GPIO_Pin = GPIO_Pin_9;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &gpio);
    gpio.GPIO_Pin = GPIO_Pin_10;
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &gpio);
    /* 板载 LED0 接 PA8，低电平点亮。先置高再切换为输出。 */
    GPIO_SetBits(GPIOA, GPIO_Pin_8);
    gpio.GPIO_Pin = GPIO_Pin_8;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOA, &gpio);
    USART_StructInit(&uart);
    uart.USART_BaudRate = 115200;
    uart.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init(USART1, &uart);
    USART_Cmd(USART1, ENABLE);
    if (SysTick_Config(SystemCoreClock / 1000U) != 0) {
        while (1) { }
    }
}
void board_tick_isr(void) { ++ticks_ms; }
uint32_t board_millis(void) { return ticks_ms; }
bool board_rain(void) { return GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_9) == Bit_RESET; }
void board_set_led0(bool on)
{
    if (on) {
        GPIO_ResetBits(GPIOA, GPIO_Pin_8);
    } else {
        GPIO_SetBits(GPIOA, GPIO_Pin_8);
    }
}

void board_write(const char *text)
{
    while (*text != '\0') {
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) { }
        USART_SendData(USART1, (uint8_t)*text++);
    }
}
void board_wait(void) { __WFI(); }
