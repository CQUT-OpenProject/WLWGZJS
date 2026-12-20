#include "board.h"

#define SAMPLE_PERIOD_MS        1U
#define ENCODER_PULSES_PER_REV  20U
#define ENCODER_EDGES_PER_PULSE 4U
#define TENTHS_DEG_PER_REV      3600U

/*
 * 格雷码循环状态序列，ab = (A << 1) | B。
 * 依据 EC11 规格书（20 脉冲/360°，定位点 A=1, B=1）：
 *   10 (2) -> 11 (3) -> 01 (1) -> 00 (0) -> 10 (2)
 *   若上一时刻状态 last 等于当前状态 cur 的前驱，则为顺时针 (CW, +1)；
 *   若等于当前状态的后继，则为逆时针 (CCW, -1)；
 *   未变化或双沿异常跳变（如 00 <-> 11）记为 0，忽略毛刺。
 */
static const uint8_t PHASE_SEQ[4] = { 2U, 3U, 1U, 0U };

typedef struct {
    uint8_t last_ab;
    int32_t raw_steps;
    int32_t last_detent_raw;
    int32_t detent_count;
} encoder_state_t;

static void encoder_init_state(encoder_state_t *state, uint8_t initial_ab)
{
    state->last_ab = (uint8_t)(initial_ab & 0x03U);
    state->raw_steps = 0;
    state->last_detent_raw = 0;
    state->detent_count = 0;
}

static int8_t decode_direction(uint8_t last_ab, uint8_t cur_ab)
{
    if (cur_ab == last_ab) {
        return 0;
    }

    for (uint8_t i = 0U; i < 4U; ++i) {
        if (cur_ab == PHASE_SEQ[i]) {
            uint8_t prev_state = PHASE_SEQ[(i + 3U) & 0x03U];
            uint8_t next_state = PHASE_SEQ[(i + 1U) & 0x03U];
            if (last_ab == prev_state) {
                return 1;   /* CW：上一状态为当前状态的前驱 */
            }
            if (last_ab == next_state) {
                return -1;  /* CCW：上一状态为当前状态的后继 */
            }
            break;          /* 双沿异常跳变，忽略毛刺 */
        }
    }

    return 0;
}

static int32_t encoder_update(encoder_state_t *state, uint8_t cur_ab)
{
    uint8_t ab = (uint8_t)(cur_ab & 0x03U);
    int8_t edge_delta = decode_direction(state->last_ab, ab);

    state->last_ab = ab;
    state->raw_steps += edge_delta;

    /* 满一个定位点（4 次有效边沿跳变）才更新步数，避免回弹抖动导致反复跳变。 */
    int32_t raw_delta = state->raw_steps - state->last_detent_raw;
    int32_t step_delta = 0;
    if (raw_delta >= (int32_t)ENCODER_EDGES_PER_PULSE) {
        step_delta = raw_delta / (int32_t)ENCODER_EDGES_PER_PULSE;
    } else if (raw_delta <= -(int32_t)ENCODER_EDGES_PER_PULSE) {
        step_delta = raw_delta / (int32_t)ENCODER_EDGES_PER_PULSE;
    }

    if (step_delta != 0) {
        state->detent_count += step_delta;
        state->last_detent_raw += step_delta * (int32_t)ENCODER_EDGES_PER_PULSE;
    }

    return step_delta;
}

static uint32_t abs_i32(int32_t value)
{
    if (value < 0) {
        return (uint32_t)(0U - (uint32_t)value);
    }
    return (uint32_t)value;
}

static uint32_t detents_to_tenths_deg_mag(uint32_t detents_mag)
{
    return (detents_mag * TENTHS_DEG_PER_REV + ENCODER_PULSES_PER_REV / 2U) /
           ENCODER_PULSES_PER_REV;
}

static void write_tenths_deg(uint32_t tenths_deg)
{
    board_write_u32(tenths_deg / 10U);
    board_write(".");
    board_write_u32(tenths_deg % 10U);
}

static void write_signed_i32(int32_t value)
{
    if (value > 0) {
        board_write("+");
    } else if (value < 0) {
        board_write("-");
    }
    board_write_u32(abs_i32(value));
}

static void report_detent(int32_t step_delta, int32_t detent_count)
{
    uint32_t total_tenths_mag = detents_to_tenths_deg_mag(abs_i32(detent_count));
    int32_t mod_detents = detent_count % (int32_t)ENCODER_PULSES_PER_REV;
    if (mod_detents < 0) {
        mod_detents += (int32_t)ENCODER_PULSES_PER_REV;
    }
    uint32_t mod_tenths = detents_to_tenths_deg_mag((uint32_t)mod_detents);

    board_write("Dir: ");
    board_write((step_delta > 0) ? "CW " : "CCW");
    board_write(" | Count: ");
    write_signed_i32(detent_count);
    board_write(" | Angle: ");
    if (detent_count > 0) {
        board_write("+");
    } else if (detent_count < 0) {
        board_write("-");
    }
    write_tenths_deg(total_tenths_mag);
    board_write(" deg | Mod: ");
    write_tenths_deg(mod_tenths);
    board_write(" deg\r\n");
}

int main(void)
{
    encoder_state_t encoder;

    board_init();
    encoder_init_state(&encoder, board_read_encoder_ab());

    board_write("EC11 Encoder Ready (");
    board_write_u32(ENCODER_PULSES_PER_REV);
    board_write(" PPR, ");
    write_tenths_deg(detents_to_tenths_deg_mag(1U));
    board_write(" deg/step)\r\n");

    uint32_t last_sample_ms = board_millis();
    while (1) {
        uint32_t now_ms = board_millis();
        if (now_ms - last_sample_ms >= SAMPLE_PERIOD_MS) {
            last_sample_ms = now_ms;
            int32_t step_delta = encoder_update(&encoder, board_read_encoder_ab());
            if (step_delta != 0) {
                report_detent(step_delta, encoder.detent_count);
            }
        }

        board_wait();
    }
}
