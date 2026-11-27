#include "board.h"

#define DEBOUNCE_MS 30U
#define REPORT_MS 1000U

typedef struct {
    bool candidate;
    bool stable;
    bool initialized;
    uint32_t since;
} Debounce;

/* 输入连续保持 30 ms 后，才接受与当前稳定值不同的读数。 */
static bool sample(Debounce *d, bool value, uint32_t now)
{
    if (!d->initialized || value != d->candidate) {
        d->candidate = value;
        d->since = now;
        d->initialized = true;
    }
    if ((uint32_t)(now - d->since) >= DEBOUNCE_MS && d->stable != d->candidate) {
        d->stable = d->candidate;
        return true;
    }
    return false;
}

int main(void)
{
    Debounce rain = {0};
    uint32_t last_report = 0;

    board_init();
    board_write("Rain detection ready\r\n");

    while (1) {
        uint32_t now = board_millis();
        bool changed = sample(&rain, board_rain(), now);

        if (changed) {
            board_set_led0(rain.stable);
        }
        if (changed || (uint32_t)(now - last_report) >= REPORT_MS) {
            board_write(rain.stable ? "Rain\r\n" : "No Rain\r\n");
            last_report = now;
        }
        board_wait();
    }
}
