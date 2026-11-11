#include "board.h"
#include "vibration.h"
#include "stm32f10x.h"

/* PB5 和 TFT 的 D5 是同一个脚，做实验前要把 TFT 屏拔掉。 */
#define SENSOR_PORT GPIOB
#define SENSOR_PORT_CLOCK RCC_APB2Periph_GPIOB
#define SENSOR_PIN GPIO_Pin_5
#define SENSOR_EXTI_PORT GPIO_PortSourceGPIOB
#define SENSOR_EXTI_PIN GPIO_PinSource5
#define SENSOR_EXTI_LINE EXTI_Line5
#define SENSOR_EXTI_IRQ EXTI9_5_IRQn

static volatile uint32_t ticks_ms;
static volatile VibrationDetector detector;

void board_init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    SystemCoreClockUpdate();
    
    DBGMCU_Config(DBGMCU_SLEEP, ENABLE);

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | SENSOR_PORT_CLOCK |
                           RCC_APB2Periph_AFIO | RCC_APB2Periph_USART1, ENABLE);

    /* 振动传感器空闲时是高电平，所以用上拉输入。 */
    GPIO_InitStructure.GPIO_Pin = SENSOR_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(SENSOR_PORT, &GPIO_InitStructure);

    /* PA9 发送，PA10 接收。 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate = 115200;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init(USART1, &USART_InitStructure);
    USART_Cmd(USART1, ENABLE);

    ticks_ms = 0;
    vibration_init(&detector);

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    if (SysTick_Config(SystemCoreClock / 1000) != 0) {
        while (1) {
        }
    }
    /* 毫秒中断比传感器中断优先，避免数脉冲时把计时拖住。 */
    NVIC_SetPriority(SysTick_IRQn, 0);

    GPIO_EXTILineConfig(SENSOR_EXTI_PORT, SENSOR_EXTI_PIN);
    EXTI_InitStructure.EXTI_Line = SENSOR_EXTI_LINE;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    if (VIBRATION_RISING_EDGE != 0) {
        EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
    } else {
        EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;
    }
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_ClearITPendingBit(SENSOR_EXTI_LINE);
    EXTI_Init(&EXTI_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = SENSOR_EXTI_IRQ;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

void board_tick_isr(void)
{
    ticks_ms = ticks_ms + 1;
}

void board_vibration_exti_isr(void)
{
    if (EXTI_GetITStatus(SENSOR_EXTI_LINE) != RESET) {
        EXTI_ClearITPendingBit(SENSOR_EXTI_LINE);
        vibration_record_pulse(&detector, ticks_ms);
    }
}

bool board_vibration_active(uint32_t *sample_ms)
{
    uint32_t primask;
    uint32_t now_ms;
    bool active;

    /* 先关中断，把时间和检测结果一次取完，再恢复原来的中断开关。 */
    primask = __get_PRIMASK();
    __disable_irq();
    now_ms = ticks_ms;
    active = vibration_update(&detector, now_ms);
    __set_PRIMASK(primask);

    *sample_ms = now_ms;
    return active;
}

void board_usart1_write_str(const char *text)
{
    uint16_t i;

    i = 0;
    while (text[i] != '\0') {
        while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) {
        }
        USART_SendData(USART1, (uint8_t)text[i]);
        i = i + 1;
    }
}

void board_wait_for_interrupt(void)
{
    __WFI();
}
