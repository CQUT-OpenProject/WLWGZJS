#include "board.h"

#define SAMPLE_PERIOD_MS 100U
#define TRIG_PULSE_US 20U
#define ECHO_TIMEOUT_US 30000U
#define US_PER_CM 58U
#define MIN_ECHO_US (2U * US_PER_CM)
#define MAX_ECHO_US (400U * US_PER_CM)

static bool wait_for_echo_level(bool high, uint16_t start_us, uint16_t *edge_us)
{
    for (;;) {
        bool echo_high = board_echo_high();
        uint16_t now_us = board_micros();

        /* 无符号 16 位时间差在 TIM2 回绕后仍然有效。 */
        if ((uint16_t)(now_us - start_us) >= ECHO_TIMEOUT_US) {
            return false;
        }
        if (echo_high == high) {
            *edge_us = now_us;
            return true;
        }
    }
}

static bool measure_echo(uint16_t *width_us)
{
    uint16_t rise_us;
    uint16_t fall_us;

    if (board_echo_high()) {
        return false;
    }

    board_set_trig(true);
    uint16_t trigger_us = board_micros();
    while ((uint16_t)(board_micros() - trigger_us) < TRIG_PULSE_US) { }
    board_set_trig(false);

    if (!wait_for_echo_level(true, board_micros(), &rise_us) ||
        !wait_for_echo_level(false, rise_us, &fall_us)) {
        return false;
    }

    uint16_t echo_us = (uint16_t)(fall_us - rise_us);
    if (echo_us < MIN_ECHO_US || echo_us > MAX_ECHO_US) {
        return false;
    }

    *width_us = echo_us;
    return true;
}

static void report_measurement(void)
{
    uint16_t echo_us;
    if (!measure_echo(&echo_us)) {
        board_write("No valid echo\r\n");
        return;
    }

    uint32_t tenths_cm = (echo_us * 10U + US_PER_CM / 2U) / US_PER_CM;
    board_write("Distance: ");
    board_write_u32(tenths_cm / 10U);
    board_write(".");
    board_write_u32(tenths_cm % 10U);
    board_write(" cm\r\n");
}

int main(void)
{
    board_init();
    uint32_t last_sample_ms = board_millis();

    while (1) {
        uint32_t now_ms = board_millis();
        if (now_ms - last_sample_ms >= SAMPLE_PERIOD_MS) {
            last_sample_ms = now_ms;
            report_measurement();
        }

        board_wait();
    }
}
