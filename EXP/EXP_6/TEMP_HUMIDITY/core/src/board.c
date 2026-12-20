#include "board.h"
#include "stm32f10x.h"

#define DHT11_PIN GPIO_Pin_0
#define TIM2_TICK_HZ 1000000U

static volatile uint32_t ticks_ms;

static void init_timer(void)
{
    RCC_ClocksTypeDef clocks;
    TIM_TimeBaseInitTypeDef timer;

    RCC_GetClocksFreq(&clocks);
    uint32_t timer_hz = clocks.PCLK1_Frequency;
    /* APB1 分频大于 1 时，TIM2 的输入时钟为 PCLK1 的两倍。 */
    if (clocks.PCLK1_Frequency < clocks.HCLK_Frequency) {
        timer_hz *= 2U;
    }

    TIM_TimeBaseStructInit(&timer);
    timer.TIM_Prescaler = (uint16_t)(timer_hz / TIM2_TICK_HZ - 1U);
    timer.TIM_Period = UINT16_MAX;
    TIM_TimeBaseInit(TIM2, &timer);
    TIM_Cmd(TIM2, ENABLE);
}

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
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    /* DATA 接 PA0，空闲时释放总线由模块板载 4.7 kΩ 上拉（配合内部上拉）拉高。 */
    GPIO_ResetBits(GPIOA, DHT11_PIN);
    board_dht11_release();

    gpio.GPIO_Pin = GPIO_Pin_9;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &gpio);

    USART_StructInit(&uart);
    uart.USART_BaudRate = 115200U;
    uart.USART_Mode = USART_Mode_Tx;
    USART_Init(USART1, &uart);
    USART_Cmd(USART1, ENABLE);

    init_timer();
    if (SysTick_Config(SystemCoreClock / 1000U) != 0U) {
        while (1) { }
    }
}

void board_tick_isr(void) { ++ticks_ms; }

uint32_t board_millis(void) { return ticks_ms; }

uint16_t board_micros(void) { return TIM_GetCounter(TIM2); }

void board_delay_us(uint16_t us)
{
    uint16_t start = board_micros();
    while ((uint16_t)(board_micros() - start) < us) { }
}

void board_delay_ms(uint32_t ms)
{
    uint32_t start = board_millis();
    while ((uint32_t)(board_millis() - start) < ms) {
        board_wait();
    }
}

void board_dht11_drive_low(void)
{
    GPIO_InitTypeDef gpio;

    GPIO_ResetBits(GPIOA, DHT11_PIN);
    gpio.GPIO_Pin = DHT11_PIN;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(GPIOA, &gpio);
}

void board_dht11_release(void)
{
    GPIO_InitTypeDef gpio;

    gpio.GPIO_Pin = DHT11_PIN;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &gpio);
}

bool board_dht11_read(void)
{
    return GPIO_ReadInputDataBit(GPIOA, DHT11_PIN) == Bit_SET;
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
