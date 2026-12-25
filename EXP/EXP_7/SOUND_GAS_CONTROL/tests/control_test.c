#include "control.h"
#include <assert.h>

int main(void)
{
    LampControl state = {0};
    control_update(&state, 0, false, false);
    assert(!state.lamp_on);

    control_update(&state, 100, true, false);
    assert(state.lamp_on);
    control_update(&state, 200, false, false);
    control_update(&state, 6100, true, false);
    control_update(&state, 10099, false, false);
    assert(state.lamp_on);
    control_update(&state, 10100, false, false);
    assert(!state.lamp_on);

    control_update(&state, 11000, true, true);
    assert(!state.lamp_on);
    control_update(&state, 12000, true, false);
    assert(!state.lamp_on);
    control_update(&state, 13000, false, false);
    control_update(&state, 14000, true, false);
    assert(state.lamp_on);
    control_update(&state, 17000, true, true);
    assert(!state.lamp_on);
    control_update(&state, 18000, true, false);
    assert(!state.lamp_on);

    control_update(&state, UINT32_MAX - 499U, false, false);
    control_update(&state, UINT32_MAX - 499U, true, false);
    control_update(&state, 9499, true, false);
    assert(state.lamp_on);
    control_update(&state, 9500, true, false);
    assert(!state.lamp_on);
    control_update(&state, 9501, true, false);
    assert(!state.lamp_on);
    return 0;
}
