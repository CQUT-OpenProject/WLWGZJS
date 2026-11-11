#include "board.h"
#include "vibration_config.h"

int main(void)
{
    bool has_reported;
    bool last_active;
    bool active;
    uint32_t last_report_ms;
    uint32_t now_ms;
    uint32_t passed_ms;

    board_init();
    has_reported = false;
    last_active = false;
    last_report_ms = 0;

    while (1) {
        active = board_vibration_active(&now_ms);
        passed_ms = now_ms - last_report_ms;

        /* 第一次、状态变了，或者到了 1 秒，就上报一次。 */
        if (has_reported == false || active != last_active ||
            passed_ms >= VIBRATION_REPORT_INTERVAL_MS) {
            if (active == true) {
                board_usart1_write_str("Vibration\r\n");
            } else {
                board_usart1_write_str("No Vibration\r\n");
            }
            has_reported = true;
            last_active = active;
            last_report_ms = now_ms;
        }

        board_wait_for_interrupt();
    }
}
