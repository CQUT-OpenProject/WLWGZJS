#include "board.h"

#define KEY_DEBOUNCE_MS 30U
#define PIR_DEBOUNCE_MS 50U
#define PIR_STARTUP_MS 1000U
#define RELAY_HOLD_MS 5000U
#define DEMO_TOGGLE_MS 3000U
#define REPORT_MS 1000U

typedef enum {
    MODE_AUTO = 0,
    MODE_MANUAL,
    MODE_DEMO
} ControlMode;

typedef struct {
    bool candidate;
    bool stable;
    bool initialized;
    uint32_t since;
} Debounce;

/* 输入连续保持 debounce_ms 后，才接受与当前稳定值不同的读数。 */
static bool sample(Debounce *d, bool value, uint32_t now, uint32_t debounce_ms)
{
    if (!d->initialized || value != d->candidate) {
        d->candidate = value;
        d->since = now;
        d->initialized = true;
    }
    if ((uint32_t)(now - d->since) >= debounce_ms && d->stable != d->candidate) {
        d->stable = d->candidate;
        return true;
    }
    return false;
}

static void apply_output(bool *relay_on, bool on)
{
    *relay_on = on;
    board_set_relay(on);
    board_set_led0(on);
}

static const char *mode_tag(ControlMode mode)
{
    switch (mode) {
    case MODE_AUTO:
        return "[AUTO] ";
    case MODE_MANUAL:
        return "[MANUAL] ";
    case MODE_DEMO:
        return "[DEMO] ";
    }
    return "[AUTO] ";
}

static void print_help(void)
{
    board_write("Cmd: 1=ON 0=OFF a=AUTO d=DEMO t=HOLD(5s/0s) s=STAT c=CLR h=HELP\r\n");
}

static void print_status(ControlMode mode, bool pir_active, bool relay_on,
                         uint32_t hold_ms, uint32_t count)
{
    board_write(mode_tag(mode));
    board_write("PIR=");
    board_write(pir_active ? "1" : "0");
    board_write(" Relay=");
    board_write(relay_on ? "ON" : "OFF");
    board_write(" Hold=");
    board_write_u32(hold_ms / 1000U);
    board_write("s Count=");
    board_write_u32(count);
    board_write("\r\n");
}

int main(void)
{
    Debounce pir = {0};
    Debounce key0 = {0};
    ControlMode mode = MODE_AUTO;
    bool relay_on = false;
    bool hold_pending = false;
    uint32_t hold_ms = RELAY_HOLD_MS;
    uint32_t hold_since = 0;
    uint32_t pir_high_since = 0;
    uint32_t detect_count = 0;
    uint32_t demo_since = 0;
    uint32_t last_report = 0;

    board_init();
    board_write("PIR & Relay control ready\r\n");
    board_write("Note: HC-SR501 detects motion (not static hand); warms up ~30-60s\r\n");
    print_help();

    while (1) {
        uint32_t now = board_millis();
        char cmd;

        while (board_read_char(&cmd)) {
            if (cmd == '\r' || cmd == '\n' || cmd == ' ' || cmd == '\t') {
                continue;
            }
            switch (cmd) {
            case '1':
                mode = MODE_MANUAL;
                hold_pending = false;
                apply_output(&relay_on, true);
                board_write("[MANUAL] Relay ON\r\n");
                last_report = now;
                break;
            case '0':
                mode = MODE_MANUAL;
                hold_pending = false;
                apply_output(&relay_on, false);
                board_write("[MANUAL] Relay OFF\r\n");
                last_report = now;
                break;
            case 'a':
            case 'A':
                mode = MODE_AUTO;
                hold_pending = false;
                apply_output(&relay_on, pir.stable);
                if (pir.stable) {
                    pir_high_since = now;
                }
                board_write("[AUTO] Link enabled -> Relay ");
                board_write(relay_on ? "ON\r\n" : "OFF\r\n");
                last_report = now;
                break;
            case 'd':
            case 'D':
                mode = MODE_DEMO;
                hold_pending = false;
                demo_since = now;
                apply_output(&relay_on, true);
                board_write("[DEMO] Relay ON\r\n");
                last_report = now;
                break;
            case 't':
            case 'T':
                hold_ms = (hold_ms == 0U) ? RELAY_HOLD_MS : 0U;
                if (hold_ms == 0U && mode == MODE_AUTO && hold_pending) {
                    hold_pending = false;
                    apply_output(&relay_on, false);
                }
                board_write("Hold time: ");
                board_write_u32(hold_ms / 1000U);
                board_write(hold_ms == 0U ? "s (raw follow)\r\n" : "s\r\n");
                last_report = now;
                break;
            case 's':
            case 'S':
                print_status(mode, pir.stable, relay_on, hold_ms, detect_count);
                last_report = now;
                break;
            case 'c':
            case 'C':
                detect_count = 0;
                board_write("Count cleared\r\n");
                last_report = now;
                break;
            case 'h':
            case 'H':
            case '?':
                print_help();
                last_report = now;
                break;
            default:
                board_write("Unknown cmd (h=help)\r\n");
                break;
            }
        }

        if (sample(&key0, board_key0(), now, KEY_DEBOUNCE_MS) && key0.stable) {
            mode = MODE_MANUAL;
            hold_pending = false;
            apply_output(&relay_on, !relay_on);
            board_write("[MANUAL] KEY0 -> Relay ");
            board_write(relay_on ? "ON\r\n" : "OFF\r\n");
            last_report = now;
        }

        /* 上电 1 秒内屏蔽引脚瞬态毛刺，随后持续采样人体红外输出。 */
        if (now >= PIR_STARTUP_MS && sample(&pir, board_pir(), now, PIR_DEBOUNCE_MS)) {
            if (pir.stable) {
                pir_high_since = now;
                if (mode == MODE_AUTO) {
                    if (!relay_on) {
                        ++detect_count;
                        hold_pending = false;
                        apply_output(&relay_on, true);
                        board_write("[AUTO] Motion #");
                        board_write_u32(detect_count);
                        board_write(" -> Relay ON\r\n");
                    } else {
                        /* 保持期内再次触发：续期保持，不重复计数也不抖动继电器。 */
                        hold_pending = false;
                        board_write("[AUTO] Retriggered -> Keep Relay ON\r\n");
                    }
                } else {
                    board_write("[DIAG] PIR=1\r\n");
                }
            } else {
                uint32_t high_ms = (uint32_t)(now - pir_high_since);
                if (mode == MODE_AUTO) {
                    if (relay_on) {
                        if (hold_ms == 0U) {
                            hold_pending = false;
                            apply_output(&relay_on, false);
                            board_write("[AUTO] PIR low (");
                            board_write_u32(high_ms);
                            board_write("ms) -> Relay OFF\r\n");
                        } else {
                            hold_pending = true;
                            hold_since = now;
                            board_write("[AUTO] PIR low (");
                            board_write_u32(high_ms);
                            board_write("ms), holding ");
                            board_write_u32(hold_ms / 1000U);
                            board_write("s\r\n");
                        }
                    }
                } else {
                    board_write("[DIAG] PIR=0 (");
                    board_write_u32(high_ms);
                    board_write("ms)\r\n");
                }
            }
            last_report = now;
        }

        if (mode == MODE_AUTO && hold_pending && (uint32_t)(now - hold_since) >= hold_ms) {
            hold_pending = false;
            apply_output(&relay_on, false);
            board_write("[AUTO] Clear (#");
            board_write_u32(detect_count);
            board_write(") -> Relay OFF\r\n");
            last_report = now;
        }

        if (mode == MODE_DEMO && (uint32_t)(now - demo_since) >= DEMO_TOGGLE_MS) {
            demo_since = now;
            apply_output(&relay_on, !relay_on);
            board_write("[DEMO] Relay ");
            board_write(relay_on ? "ON\r\n" : "OFF\r\n");
            last_report = now;
        }

        if ((uint32_t)(now - last_report) >= REPORT_MS) {
            print_status(mode, pir.stable, relay_on, hold_ms, detect_count);
            last_report = now;
        }

        board_wait();
    }
}
