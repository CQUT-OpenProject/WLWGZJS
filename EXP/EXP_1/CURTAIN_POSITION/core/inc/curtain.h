#ifndef CURTAIN_H
#define CURTAIN_H

#include <stdbool.h>
#include <stdint.h>

/* 窗帘现在停在哪一边。 */
typedef enum {
    CURTAIN_MIDDLE,
    CURTAIN_LEFT,
    CURTAIN_RIGHT,
    CURTAIN_ERROR
} CurtainPosition;

/* 保存采样和消抖用到的状态。 */
typedef struct {
    CurtainPosition candidate;
    CurtainPosition stable;
    uint32_t candidate_since_ms;
    bool has_candidate;
    bool has_stable;
} CurtainDetector;

void curtain_init(CurtainDetector *detector);

/* 传入两个引脚的电平。第一次稳定，或者稳定位置变了，返回 true。 */
bool curtain_sample(CurtainDetector *detector, bool left_high,
                    bool right_high, uint32_t now_ms);

/* 已经得到稳定位置时返回 true，并把结果写到 position。 */
bool curtain_get_position(const CurtainDetector *detector,
                          CurtainPosition *position);

/* 把位置转换成串口要打印的单词。 */
const char *curtain_position_text(CurtainPosition position);

#endif
