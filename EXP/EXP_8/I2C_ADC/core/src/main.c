#include "board.h"
#include "control.h"

static void report(const Control *state, AdcSample sample)
{
    board_write("Light=");
    board_write_u32(sample.light);
    board_write(" Dark>=");
    board_write_u32(state->dark_limit);
    board_write(" LED=");
    board_write(state->dark ? "ON" : "OFF");
    board_write(" NTC=");
    board_write_u32(sample.thermal);
    board_write(" Hot<=");
    board_write_u32(state->hot_limit);
    board_write(state->hot ? " ALARM: HIGH TEMP\r\n" : " OK\r\n");
}

int main(void)
{
    Control state = {0};
    AdcSample sample;
    board_init();
    board_write("PCF8591: keep sensors clear during calibration\r\n");
    while (1) {
        if (!pcf8591_read(&sample)) {
            board_set_leds(false);
            board_write("I2C ERROR: check module and wiring\r\n");
        } else if (control_update(&state, sample)) {
            board_set_leds(state.dark);
            report(&state, sample);
        } else {
            board_write("CAL ");
            board_write_u32(state.count);
            board_write("\r\n");
        }
        board_delay_ms(250);
    }
}
