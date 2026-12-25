#include "control.h"

#define BASELINE_COUNT 8U
#define DARK_OFFSET 10U
#define HOT_OFFSET 3U

bool control_update(Control *state, AdcSample sample)
{
    if (state->count < BASELINE_COUNT) {
        state->light_sum += sample.light;
        state->thermal_sum += sample.thermal;
        ++state->count;
        if (state->count == BASELINE_COUNT) {
            unsigned light = state->light_sum / BASELINE_COUNT;
            unsigned thermal = state->thermal_sum / BASELINE_COUNT;
            state->dark_limit = light > 255U - DARK_OFFSET ? 255U : light + DARK_OFFSET;
            state->hot_limit = thermal < HOT_OFFSET ? 0U : thermal - HOT_OFFSET;
        }
        return false;
    }

    state->dark = sample.light >= state->dark_limit;
    state->hot = sample.thermal <= state->hot_limit;
    return true;
}
