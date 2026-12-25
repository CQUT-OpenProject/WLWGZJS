#include "board.h"
#include "stm32f10x.h"

static volatile uint32_t ticks_ms;

void board_init(void)
{
    GPIO_InitTypeDef gpio;
    USART_InitTypeDef uart;

    SystemCoreClockUpdate();
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB |
                           RCC_APB2Periph_GPIOC | RCC_APB2Periph_USART1, ENABLE);

    /* PC9 高电平吸合，先置低再配置输出。 */
    GPIO_ResetBits(GPIOC, GPIO_Pin_9);
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    gpio.GPIO_Pin = GPIO_Pin_9;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOC, &gpio);

    /* YL-56 DOUT 和 MQ-2 DO 均为低电平有效。PB12 使用浮空输入。 */
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    gpio.GPIO_Pin = GPIO_Pin_8;
    GPIO_Init(GPIOC, &gpio);
    gpio.GPIO_Pin = GPIO_Pin_12;
    GPIO_Init(GPIOB, &gpio);

    gpio.GPIO_Pin = GPIO_Pin_9;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &gpio);

    USART_StructInit(&uart);
    uart.USART_BaudRate = 115200U;
    uart.USART_Mode = USART_Mode_Tx;
    USART_Init(USART1, &uart);
    USART_Cmd(USART1, ENABLE);

    if (SysTick_Config(SystemCoreClock / 1000U) != 0U) {
        while (1) { }
    }
}

void board_tick_isr(void)
{
    ++ticks_ms;
}

uint32_t board_millis(void)
{
    return ticks_ms;
}

bool board_sound(void)
{
    return GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_8) == Bit_RESET;
}

bool board_gas(void)
{
    return GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_12) == Bit_RESET;
}

void board_set_relay(bool on)
{
    GPIO_WriteBit(GPIOC, GPIO_Pin_9, on ? Bit_SET : Bit_RESET);
}

static void board_write_char(char ch)
{
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) { }
    USART_SendData(USART1, (uint8_t)ch);
}

void board_write(const char *text)
{
    while (*text != '\0') {
        board_write_char(*text++);
    }
}

void board_write_u32(uint32_t value)
{
    char digits[10];
    uint32_t count = 0;

    do {
        digits[count++] = (char)('0' + value % 10U);
        value /= 10U;
    } while (value != 0U);

    while (count > 0U) {
        board_write_char(digits[--count]);
    }
}
