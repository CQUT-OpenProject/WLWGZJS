#include "board.h"
#include "curtain_config.h"
#include "stm32f10x.h"

/* 传感器接在 TFT 的数据口上，下载运行前要把 TFT 屏拔掉。 */
#define SENSOR_PORT GPIOB
#define SENSOR_PORT_CLOCK RCC_APB2Periph_GPIOB
#define LEFT_SENSOR_PIN GPIO_Pin_0
#define RIGHT_SENSOR_PIN GPIO_Pin_1

static volatile uint32_t ticks_ms;

void board_init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;

    SystemCoreClockUpdate();

    DBGMCU_Config(DBGMCU_SLEEP, ENABLE);

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | SENSOR_PORT_CLOCK |
                           RCC_APB2Periph_USART1, ENABLE);

    GPIO_InitStructure.GPIO_Pin = LEFT_SENSOR_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    if (CURTAIN_LEFT_ACTIVE_LEVEL != 0) {
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
    } else {
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    }
    GPIO_Init(SENSOR_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = RIGHT_SENSOR_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    if (CURTAIN_RIGHT_ACTIVE_LEVEL != 0) {
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
    } else {
        GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    }
    GPIO_Init(SENSOR_PORT, &GPIO_InitStructure);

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
    if (SysTick_Config(SystemCoreClock / 1000) != 0) {
        while (1) {
        }
    }
}

uint32_t board_millis(void)
{
    return ticks_ms;
}

void board_tick_isr(void)
{
    ticks_ms = ticks_ms + 1;
}

BoardSensorLevels board_read_sensor_levels(void)
{
    BoardSensorLevels result;
    uint16_t pin_data;

    /* 整个端口读一次，左右两个脚来自同一次采样。 */
    pin_data = GPIO_ReadInputData(SENSOR_PORT);

    if ((pin_data & LEFT_SENSOR_PIN) != 0) {
        result.left_high = true;
    } else {
        result.left_high = false;
    }

    if ((pin_data & RIGHT_SENSOR_PIN) != 0) {
        result.right_high = true;
    } else {
        result.right_high = false;
    }

    return result;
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
