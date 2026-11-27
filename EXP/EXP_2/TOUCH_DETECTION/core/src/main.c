#include "board.h"

#define DEBOUNCE_MS 30U
#define REPORT_MS 1000U
#define TOUCH_STARTUP_MS 600U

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
    Debounce touch = {0};
    uint32_t last_report = 0;

    board_init();
    board_write("Touch detection ready\r\n");

    while (1) {
        uint32_t now = board_millis();
        /* 触摸模块上电需要约 0.5 秒校准，期间保持 LED0 熄灭。 */
        bool changed = now >= TOUCH_STARTUP_MS &&
                       sample(&touch, board_touch(), now);

        if (changed) {
            board_set_led0(touch.stable);
        }
        if (changed || (uint32_t)(now - last_report) >= REPORT_MS) {
            board_write(touch.stable ? "Touch\r\n" : "No Touch\r\n");
            last_report = now;
        }
        board_wait();
    }
}
