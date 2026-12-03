#include "board.h"
#include "stm32f10x.h"

#define RX_BUF_SIZE 32U
#define RX_BUF_MASK (RX_BUF_SIZE - 1U)

static volatile uint32_t ticks_ms;
static volatile uint8_t rx_buf[RX_BUF_SIZE];
static volatile uint8_t rx_head;
static volatile uint8_t rx_tail;

static void board_write_char(char ch)
{
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) { }
    USART_SendData(USART1, (uint8_t)ch);
}

void board_init(void)
{
    GPIO_InitTypeDef gpio;
    USART_InitTypeDef uart;
    NVIC_InitTypeDef nvic;

    SystemCoreClockUpdate();
    DBGMCU_Config(DBGMCU_SLEEP, ENABLE);

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC |
                           RCC_APB2Periph_USART1, ENABLE);

    /* HC-SR501 OUT 接 PC8，高电平（3.3 V）有效。 */
    gpio.GPIO_Pin = GPIO_Pin_8;
    gpio.GPIO_Mode = GPIO_Mode_IPD;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOC, &gpio);

    /* 板载 KEY0 接 PC5，按下为低电平。 */
    gpio.GPIO_Pin = GPIO_Pin_5;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOC, &gpio);

    /* 继电器 IN 接 PC9，高电平触发吸合。先置低再切换为输出，防止上电误吸合。 */
    GPIO_ResetBits(GPIOC, GPIO_Pin_9);
    gpio.GPIO_Pin = GPIO_Pin_9;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOC, &gpio);

    /* 板载 LED0 接 PA8，低电平点亮。先置高再切换为输出。 */
    GPIO_SetBits(GPIOA, GPIO_Pin_8);
    gpio.GPIO_Pin = GPIO_Pin_8;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOA, &gpio);

    /* USART1: PA9 发送，PA10 接收。 */
    gpio.GPIO_Pin = GPIO_Pin_9;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &gpio);

    gpio.GPIO_Pin = GPIO_Pin_10;
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &gpio);

    USART_StructInit(&uart);
    uart.USART_BaudRate = 115200;
    uart.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init(USART1, &uart);

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    if (SysTick_Config(SystemCoreClock / 1000U) != 0) {
        while (1) { }
    }
    NVIC_SetPriority(SysTick_IRQn, 0);

    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART1, ENABLE);

    nvic.NVIC_IRQChannel = USART1_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 1;
    nvic.NVIC_IRQChannelSubPriority = 0;
    nvic.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic);
}

void board_tick_isr(void) { ++ticks_ms; }

void board_usart1_isr(void)
{
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET ||
        USART_GetFlagStatus(USART1, USART_FLAG_ORE) != RESET) {
        uint8_t byte = (uint8_t)USART_ReceiveData(USART1);
        uint8_t next = (uint8_t)((rx_head + 1U) & RX_BUF_MASK);
        if (next != rx_tail) {
            rx_buf[rx_head] = byte;
            rx_head = next;
        }
    }
}

uint32_t board_millis(void) { return ticks_ms; }

bool board_pir(void) { return GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_8) == Bit_SET; }

bool board_key0(void) { return GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_5) == Bit_RESET; }

void board_set_relay(bool on)
{
    if (on) {
        GPIO_SetBits(GPIOC, GPIO_Pin_9);
    } else {
        GPIO_ResetBits(GPIOC, GPIO_Pin_9);
    }
}

void board_set_led0(bool on)
{
    if (on) {
        GPIO_ResetBits(GPIOA, GPIO_Pin_8);
    } else {
        GPIO_SetBits(GPIOA, GPIO_Pin_8);
    }
}

bool board_read_char(char *out)
{
    if (rx_tail == rx_head) {
        return false;
    }
    *out = (char)rx_buf[rx_tail];
    rx_tail = (uint8_t)((rx_tail + 1U) & RX_BUF_MASK);
    return true;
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
