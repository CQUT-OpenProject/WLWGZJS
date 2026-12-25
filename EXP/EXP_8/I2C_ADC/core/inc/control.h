#ifndef CONTROL_H
#define CONTROL_H

#include "pcf8591.h"

typedef struct {
    uint16_t light_sum;
    uint16_t thermal_sum;
    uint8_t count;
    uint8_t dark_limit;
    uint8_t hot_limit;
    bool dark;
    bool hot;
} Control;

bool control_update(Control *state, AdcSample sample);

#endif
