#ifndef CONTROL_H
#define CONTROL_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool previous_sound;
    bool lamp_on;
    uint32_t started_ms;
} LampControl;

void control_update(LampControl *state, uint32_t now_ms, bool sound, bool gas);

#endif
