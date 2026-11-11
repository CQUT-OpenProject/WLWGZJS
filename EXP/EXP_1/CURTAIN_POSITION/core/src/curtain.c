#include "curtain.h"
#include "curtain_config.h"

#if CURTAIN_DEBOUNCE_MS == 0
#error "Debounce time must be positive"
#endif

void curtain_init(CurtainDetector *detector)
{
    detector->candidate = CURTAIN_MIDDLE;
    detector->stable = CURTAIN_MIDDLE;
    detector->candidate_since_ms = 0;
    detector->has_candidate = false;
    detector->has_stable = false;
}

bool curtain_sample(CurtainDetector *detector, bool left_high,
                    bool right_high, uint32_t now_ms)
{
    bool left_on;
    bool right_on;
    CurtainPosition now_position;
    uint32_t keep_time;

    /* 先把电平换成“这一边有没有挡住”。左右的有效电平可以不一样。 */
    if (CURTAIN_LEFT_ACTIVE_LEVEL != 0) {
        left_on = left_high;
    } else {
        left_on = !left_high;
    }

    if (CURTAIN_RIGHT_ACTIVE_LEVEL != 0) {
        right_on = right_high;
    } else {
        right_on = !right_high;
    }

    /* 两个传感器放在一起判断，不分开消抖，避免出现实际没有的组合。 */
    if (left_on && right_on) {
        now_position = CURTAIN_ERROR;
    } else if (left_on) {
        now_position = CURTAIN_LEFT;
    } else if (right_on) {
        now_position = CURTAIN_RIGHT;
    } else {
        now_position = CURTAIN_MIDDLE;
    }

    /* 读数和上次不一样，就重新开始计时。 */
    if (detector->has_candidate == false || now_position != detector->candidate) {
        detector->candidate = now_position;
        detector->candidate_since_ms = now_ms;
        detector->has_candidate = true;
        return false;
    }

    keep_time = now_ms - detector->candidate_since_ms;
    if (keep_time < CURTAIN_DEBOUNCE_MS) {
        return false;
    }

    /* 连续保持够长时间，而且和上次确认的位置不同，才算变化。 */
    if (detector->has_stable == false || now_position != detector->stable) {
        detector->stable = now_position;
        detector->has_stable = true;
        return true;
    }

    return false;
}

bool curtain_get_position(const CurtainDetector *detector,
                          CurtainPosition *position)
{
    if (detector->has_stable == false) {
        return false;
    }

    *position = detector->stable;
    return true;
}

const char *curtain_position_text(CurtainPosition position)
{
    if (position == CURTAIN_LEFT) {
        return "Left";
    }
    if (position == CURTAIN_RIGHT) {
        return "Right";
    }
    if (position == CURTAIN_MIDDLE) {
        return "Middle";
    }
    return "Error";
}
