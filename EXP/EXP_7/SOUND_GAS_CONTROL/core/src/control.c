#include "control.h"

#define LAMP_DURATION_MS 10000U

void control_update(LampControl *state, uint32_t now_ms, bool sound, bool gas)
{
    /* 禁止开灯期间也记录声音状态，避免解除禁止时把持续的声音当成新触发。 */
    bool new_sound = sound && !state->previous_sound;
    state->previous_sound = sound;

    if (gas) {
        state->lamp_on = false;
    } else if (state->lamp_on) {
        if (now_ms - state->started_ms >= LAMP_DURATION_MS) {
            state->lamp_on = false;
        }
    } else if (new_sound) {
        state->started_ms = now_ms;
        state->lamp_on = true;
    }
}
