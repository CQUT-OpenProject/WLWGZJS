#include "board.h"
#include "control.h"
#include <assert.h>

/* 记录每个时钟上升沿的 SDA 输出，并在读周期提供从机数据。 */
static bool scl = true;
static bool sda = true;
static unsigned clocks;
static unsigned starts;
static unsigned stops;
static bool bits[64];
static unsigned nack_clock;

void board_delay_us(uint16_t us)
{
    assert(us >= 5U);
}

void board_sda(bool release)
{
    if (scl && sda != release) {
        if (release) {
            ++stops;
        } else {
            ++starts;
        }
    }
    sda = release;
}

void board_scl(bool release)
{
    if (release && !scl) {
        assert(clocks < 64);
        bits[clocks++] = sda;
    }
    scl = release;
}

bool board_read_scl(void)
{
    return scl;
}

bool board_read_sda(void)
{
    assert(scl);
    if (clocks == 9 || clocks == 18 || clocks == 28) {
        return clocks == nack_clock;
    }
    if (clocks >= 29 && clocks <= 54) {
        const uint8_t data[] = {0x80, 0xA5, 0x3C};
        unsigned position = clocks - 29;
        if (position % 9 < 8) {
            assert(sda);
            return (data[position / 9] & (0x80U >> (position % 9))) != 0;
        }
    }
    return sda;
}

static uint8_t sent_byte(unsigned offset)
{
    uint8_t byte = 0;
    for (unsigned i = 0; i < 8; ++i) {
        byte = (uint8_t)((byte << 1) | bits[offset + i]);
    }
    return byte;
}

static void test_bus(void)
{
    AdcSample sample;
    assert(pcf8591_read(&sample));
    assert(starts == 2 && stops == 1 && scl && sda);
    assert(sent_byte(0) == 0x90 && sent_byte(9) == 0x04 && sent_byte(19) == 0x91);
    assert(bits[8] && bits[17] && bits[27]);
    assert(!bits[36] && !bits[45] && bits[54]);
    assert(sample.light == 0xA5 && sample.thermal == 0x3C);

    clocks = starts = stops = 0;
    nack_clock = 9;
    assert(!pcf8591_read(&sample));
    assert(starts == 1 && stops == 1 && scl && sda);
    assert(sample.light == 0xA5 && sample.thermal == 0x3C);
}

static void test_thresholds(void)
{
    Control state = {0};
    for (unsigned i = 0; i < 8; ++i) {
        assert(!control_update(&state, (AdcSample){100, 230}));
    }
    assert(state.dark_limit == 110 && state.hot_limit == 227);
    assert(control_update(&state, (AdcSample){109, 228}));
    assert(!state.dark && !state.hot);
    control_update(&state, (AdcSample){110, 228});
    assert(state.dark && !state.hot);
    control_update(&state, (AdcSample){109, 227});
    assert(!state.dark && state.hot);
    control_update(&state, (AdcSample){110, 227});
    assert(state.dark && state.hot);

    Control edge = {0};
    for (unsigned i = 0; i < 8; ++i) {
        control_update(&edge, (AdcSample){250, 1});
    }
    assert(edge.dark_limit == 255 && edge.hot_limit == 0);
}

int main(void)
{
    test_bus();
    test_thresholds();
    return 0;
}
