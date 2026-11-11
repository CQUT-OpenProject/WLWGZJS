#include "board.h"
#include "curtain.h"
#include "curtain_config.h"

int main(void)
{
    CurtainDetector detector;
    BoardSensorLevels levels;
    CurtainPosition position;
    uint32_t now_ms;
    uint32_t last_sample_ms;
    uint32_t last_report_ms;
    uint32_t passed_ms;
    bool changed;

    board_init();
    curtain_init(&detector);

    last_sample_ms = board_millis();
    last_report_ms = last_sample_ms;

    while (1) {
        now_ms = board_millis();
        passed_ms = now_ms - last_sample_ms;

        if (passed_ms >= CURTAIN_SAMPLE_INTERVAL_MS) {
            last_sample_ms = now_ms;
            levels = board_read_sensor_levels();
            changed = curtain_sample(&detector, levels.left_high,
                                     levels.right_high, now_ms);

            if (curtain_get_position(&detector, &position) == true) {
                passed_ms = now_ms - last_report_ms;
                /* 位置刚变化，或者到了定时上报的时间，就从串口打出来。 */
                if (changed == true || passed_ms >= CURTAIN_REPORT_INTERVAL_MS) {
                    board_usart1_write_str(curtain_position_text(position));
                    board_usart1_write_str("\r\n");
                    last_report_ms = now_ms;
                }
            }
        }

        board_wait_for_interrupt();
    }
}
