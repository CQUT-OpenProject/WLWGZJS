#ifndef VIBRATION_CONFIG_H
#define VIBRATION_CONFIG_H

/* 一个脉冲只数一个边沿。0 表示下降沿，1 表示上升沿。 */
#ifndef VIBRATION_RISING_EDGE
#define VIBRATION_RISING_EDGE 0U
#endif
/* 两次脉冲至少要隔开这么久，更短的当成抖动丢掉。 */
#ifndef VIBRATION_MIN_PULSE_INTERVAL_MS
#define VIBRATION_MIN_PULSE_INTERVAL_MS 2U
#endif
/* 在这么长的时间里数到足够的脉冲，才认为是振动。 */
#ifndef VIBRATION_WINDOW_MS
#define VIBRATION_WINDOW_MS 200U
#endif
#ifndef VIBRATION_REQUIRED_PULSES
#define VIBRATION_REQUIRED_PULSES 3U
#endif
/* 检测到振动后，再保持这么久的“有振动”状态。 */
#ifndef VIBRATION_HOLD_MS
#define VIBRATION_HOLD_MS 500U
#endif
#define VIBRATION_REPORT_INTERVAL_MS 1000U

#if VIBRATION_RISING_EDGE > 1
#error "VIBRATION_RISING_EDGE must be 0 or 1"
#endif

#endif
