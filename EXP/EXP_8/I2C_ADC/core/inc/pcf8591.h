#ifndef PCF8591_H
#define PCF8591_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t light;
    uint8_t thermal;
} AdcSample;

bool pcf8591_read(AdcSample *sample);

#endif
