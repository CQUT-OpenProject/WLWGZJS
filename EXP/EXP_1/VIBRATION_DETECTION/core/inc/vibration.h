#ifndef VIBRATION_H
#define VIBRATION_H

#include <stdbool.h>
#include <stdint.h>
#include "vibration_config.h"

/* 记录最近几次脉冲，用来判断是不是在振动。 */
typedef struct {
    uint32_t pulse_times_ms[VIBRATION_REQUIRED_PULSES];
    uint32_t next_index;
    uint32_t pulse_count;
    uint32_t last_pulse_ms;
    uint32_t last_qualified_ms;
    bool has_pulse;
    bool has_qualified;
} VibrationDetector;

/* 中断和主循环都会用到 detector，所以这里用 volatile。调用时自己保证不要同时改。 */
void vibration_init(volatile VibrationDetector *detector);

/* 只在选好的那一个边沿调用。间隔太短会被丢掉，丢掉时返回 false。 */
bool vibration_record_pulse(volatile VibrationDetector *detector, uint32_t now_ms);

/* 主循环里周期调用，把过期的脉冲清掉，并返回现在算不算振动。 */
bool vibration_update(volatile VibrationDetector *detector, uint32_t now_ms);

#endif
