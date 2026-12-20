#include "board.h"
#include "stm32f10x.h"

#define ENCODER_A_PIN GPIO_Pin_0
#define ENCODER_B_PIN GPIO_Pin_1

static volatile uint32_t ticks_ms;

static void board_write_char(char ch)
{
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) { }
    USART_SendData(USART1, (uint8_t)ch);
}

void board_init(void)
{
    GPIO_InitTypeDef gpio;
    USART_InitTypeDef uart;

    SystemCoreClockUpdate();
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1, ENABLE);

    /*
     * EC11 模块建议由 3.3 V 供电并与开发板共地（PA0/PA1 非 5 V 容忍引脚）。
     * PA0 接 A 相，PA1 接 B 相，开启内部上拉以兼容带/不带板载上拉电阻的模块。
     */
    gpio.GPIO_Pin = ENCODER_A_PIN | ENCODER_B_PIN;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &gpio);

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

void board_tick_isr(void) { ++ticks_ms; }

uint32_t board_millis(void) { return ticks_ms; }

uint8_t board_read_encoder_ab(void)
{
    uint8_t a = (GPIO_ReadInputDataBit(GPIOA, ENCODER_A_PIN) == Bit_SET) ? 1U : 0U;
    uint8_t b = (GPIO_ReadInputDataBit(GPIOA, ENCODER_B_PIN) == Bit_SET) ? 1U : 0U;
    return (uint8_t)((a << 1U) | b);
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
        digits[count++] = (char)('0' + (value % 10U));
        value /= 10U;
    } while (value != 0U);

    while (count > 0U) {
        board_write_char(digits[--count]);
    }
}

void board_wait(void) { __WFI(); }
