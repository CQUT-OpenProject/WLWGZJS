#ifndef CURTAIN_CONFIG_H
#define CURTAIN_CONFIG_H

/* 遮光片进入槽里时，传感器 OUT 是高电平还是低电平。左边实测挡住为高。 */
#ifndef CURTAIN_LEFT_ACTIVE_LEVEL
#define CURTAIN_LEFT_ACTIVE_LEVEL 1U
#endif
/* 右侧与左侧是同一种槽型光耦，挡住同样为高电平。 */
#ifndef CURTAIN_RIGHT_ACTIVE_LEVEL
#define CURTAIN_RIGHT_ACTIVE_LEVEL 1U
#endif

/* 同一个位置要连续保持这么久，才认为真的停住了。 */
#ifndef CURTAIN_DEBOUNCE_MS
#define CURTAIN_DEBOUNCE_MS 20U
#endif
#define CURTAIN_SAMPLE_INTERVAL_MS 1U
#define CURTAIN_REPORT_INTERVAL_MS 1000U

#if (CURTAIN_LEFT_ACTIVE_LEVEL > 1) || (CURTAIN_RIGHT_ACTIVE_LEVEL > 1)
#error "Optocoupler active levels must be 0 or 1"
#endif

#endif
