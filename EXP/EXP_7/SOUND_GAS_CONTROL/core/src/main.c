#include "board.h"
#include "control.h"

#define WARMUP_MS 20000U
#define REPORT_INTERVAL_MS 1000U

static void report(uint32_t now, bool warming, bool sound, bool gas, bool lamp)
{
    board_write_u32(now);
    board_write("ms Sound=");
    board_write(sound ? "1" : "0");
    board_write(" Gas=");
    board_write(gas ? "1" : "0");
    board_write(" Lamp=");
    board_write(lamp ? "ON" : "OFF");
    if (warming) {
        board_write(" WARMUP");
    }
    board_write("\r\n");
}

int main(void)
{
    LampControl state = {0};
    bool warming = true;
    bool last_gas = false;
    uint32_t last_report = 0;

    board_init();
    while (1) {
        bool sound = board_sound();
        bool gas = board_gas();
        uint32_t now = board_millis();
        bool ready = warming && now >= WARMUP_MS;
        if (ready) {
            warming = false;
        }

        bool previous_lamp = state.lamp_on;
        bool new_sound = sound && !state.previous_sound;
        control_update(&state, now, sound, gas || warming);
        if (state.lamp_on != previous_lamp) {
            board_set_relay(state.lamp_on);
        }

        /* 短促的声音只在触发时上报，避免连续脉冲占满串口。 */
        if (ready || gas != last_gas || state.lamp_on != previous_lamp ||
            now - last_report >= REPORT_INTERVAL_MS ||
            (new_sound && now - last_report >= 100U)) {
            report(now, warming, sound, gas, state.lamp_on);
            last_report = now;
            last_gas = gas;
        }
    }
}
