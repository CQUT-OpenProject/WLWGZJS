#include "vibration.h"

#if VIBRATION_REQUIRED_PULSES < 2
#error "Frequency detection needs multiple pulses"
#endif
#if VIBRATION_MIN_PULSE_INTERVAL_MS == 0
#error "Pulse interval must be positive"
#endif
#if VIBRATION_WINDOW_MS < (VIBRATION_MIN_PULSE_INTERVAL_MS * (VIBRATION_REQUIRED_PULSES - 1))
#error "Pulse threshold cannot fit in the time window"
#endif
#if VIBRATION_HOLD_MS == 0
#error "Hold time must be positive"
#endif

void vibration_init(volatile VibrationDetector *detector)
{
    uint32_t i;

    for (i = 0; i < VIBRATION_REQUIRED_PULSES; i++) {
        detector->pulse_times_ms[i] = 0;
    }
    detector->next_index = 0;
    detector->pulse_count = 0;
    detector->last_pulse_ms = 0;
    detector->last_qualified_ms = 0;
    detector->has_pulse = false;
    detector->has_qualified = false;
}

bool vibration_record_pulse(volatile VibrationDetector *detector, uint32_t now_ms)
{
    uint32_t interval;

    if (detector->has_pulse == true) {
        interval = now_ms - detector->last_pulse_ms;

        /* 离上一次太近，多半是抖动，这次不计数。 */
        if (interval < VIBRATION_MIN_PULSE_INTERVAL_MS) {
            return false;
        }

        /* 离上一次太远，前面记下的脉冲已经没用了，从头数。 */
        if (interval > VIBRATION_WINDOW_MS) {
            detector->pulse_count = 0;
            detector->next_index = 0;
        }
    }

    detector->has_pulse = true;
    detector->last_pulse_ms = now_ms;

    /* 数组里轮流保存最近几次脉冲的时间。 */
    detector->pulse_times_ms[detector->next_index] = now_ms;
    detector->next_index = detector->next_index + 1;
    if (detector->next_index >= VIBRATION_REQUIRED_PULSES) {
        detector->next_index = 0;
    }

    if (detector->pulse_count < VIBRATION_REQUIRED_PULSES) {
        detector->pulse_count = detector->pulse_count + 1;
    }

    return true;
}

bool vibration_update(volatile VibrationDetector *detector, uint32_t now_ms)
{
    uint32_t oldest_ms;
    uint32_t span_ms;
    uint32_t idle_ms;
    uint32_t hold_ms;

    /*
     * 脉冲个数记满以后，next_index 指着这几次里面最早的一次。
     * 最早和最晚还落在时间窗口里，就说明刚刚检测到振动。
     */
    if (detector->pulse_count == VIBRATION_REQUIRED_PULSES) {
        oldest_ms = detector->pulse_times_ms[detector->next_index];
        span_ms = detector->last_pulse_ms - oldest_ms;
        if (span_ms <= VIBRATION_WINDOW_MS) {
            detector->has_qualified = true;
            /* 用最后一次脉冲自己的时间。重复调用不会把保持时间越加越长。 */
            detector->last_qualified_ms = detector->last_pulse_ms;
        }
    }

    if (detector->has_pulse == true) {
        idle_ms = now_ms - detector->last_pulse_ms;
        if (idle_ms > VIBRATION_WINDOW_MS) {
            detector->has_pulse = false;
            detector->pulse_count = 0;
            detector->next_index = 0;
        }
    }

    if (detector->has_qualified == true) {
        hold_ms = now_ms - detector->last_qualified_ms;
        if (hold_ms >= VIBRATION_HOLD_MS) {
            detector->has_qualified = false;
        }
    }

    return detector->has_qualified;
}
