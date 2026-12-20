#include "board.h"

#define STARTUP_DELAY_MS   1500U
#define SAMPLE_PERIOD_MS   2000U
#define START_LOW_MS       20U
#define START_RELEASE_US   30U
#define BIT_SAMPLE_US      40U
#define EDGE_TIMEOUT_US    120U

typedef enum {
    DHT11_OK = 0,
    DHT11_ERR_NO_RESPONSE,
    DHT11_ERR_TIMEOUT,
    DHT11_ERR_CHECKSUM
} dht11_status_t;

typedef struct {
    uint8_t humidity;
    uint8_t humidity_dec;
    uint8_t temperature;
    uint8_t temperature_dec;
} dht11_reading_t;

static bool wait_for_level(bool high, uint16_t timeout_us)
{
    uint16_t start = board_micros();
    while (board_dht11_read() != high) {
        if ((uint16_t)(board_micros() - start) >= timeout_us) {
            return false;
        }
    }
    return true;
}

static bool dht11_parse_frame(const uint8_t frame[5], dht11_reading_t *out)
{
    uint8_t checksum = (uint8_t)(frame[0] + frame[1] + frame[2] + frame[3]);
    if (checksum != frame[4]) {
        return false;
    }

    out->humidity = frame[0];
    out->humidity_dec = frame[1];
    out->temperature = frame[2];
    out->temperature_dec = frame[3];
    return true;
}

static dht11_status_t dht11_read_byte(uint8_t *byte_out)
{
    uint8_t value = 0U;

    for (uint8_t bit = 0U; bit < 8U; ++bit) {
        /* 每一位均以约 50 us 低电平时隙开始，先等待上升沿。 */
        if (!wait_for_level(false, EDGE_TIMEOUT_US) ||
            !wait_for_level(true, EDGE_TIMEOUT_US)) {
            return DHT11_ERR_TIMEOUT;
        }

        /* 高电平 26~28 us 表示 0，约 70 us 表示 1；延时 40 us 后采样即可区分。 */
        board_delay_us(BIT_SAMPLE_US);
        value <<= 1U;
        if (board_dht11_read()) {
            value |= 1U;
            if (!wait_for_level(false, EDGE_TIMEOUT_US)) {
                return DHT11_ERR_TIMEOUT;
            }
        }
    }

    *byte_out = value;
    return DHT11_OK;
}

static dht11_status_t dht11_read_sample(dht11_reading_t *out)
{
    uint8_t frame[5] = { 0 };

    /* 1. 主机起始信号：拉低 >= 18 ms 后释放，等待 20~40 us。 */
    board_dht11_drive_low();
    board_delay_ms(START_LOW_MS);
    board_dht11_release();
    board_delay_us(START_RELEASE_US);

    /* 2. DHT11 响应信号：先拉低约 80 us，再拉高约 80 us 准备发送数据。 */
    if (!wait_for_level(false, EDGE_TIMEOUT_US) ||
        !wait_for_level(true, EDGE_TIMEOUT_US) ||
        !wait_for_level(false, EDGE_TIMEOUT_US)) {
        return DHT11_ERR_NO_RESPONSE;
    }

    /* 3. 连续读取 5 字节（40 bit），高位先出。 */
    for (uint8_t i = 0U; i < 5U; ++i) {
        dht11_status_t status = dht11_read_byte(&frame[i]);
        if (status != DHT11_OK) {
            return status;
        }
    }

    /* 4. 校验和核对。 */
    if (!dht11_parse_frame(frame, out)) {
        return DHT11_ERR_CHECKSUM;
    }

    return DHT11_OK;
}

static void report_sample(void)
{
    dht11_reading_t reading;
    dht11_status_t status = dht11_read_sample(&reading);

    if (status == DHT11_ERR_NO_RESPONSE) {
        board_write("DHT11 error: no response\r\n");
        return;
    }
    if (status == DHT11_ERR_TIMEOUT) {
        board_write("DHT11 error: timeout\r\n");
        return;
    }
    if (status == DHT11_ERR_CHECKSUM) {
        board_write("DHT11 error: checksum\r\n");
        return;
    }

    board_write("Humidity: ");
    board_write_u32(reading.humidity);
    if (reading.humidity_dec != 0U) {
        board_write(".");
        board_write_u32(reading.humidity_dec);
    }
    board_write(" %RH | Temp: ");
    board_write_u32(reading.temperature);
    if (reading.temperature_dec != 0U) {
        board_write(".");
        board_write_u32(reading.temperature_dec);
    }
    board_write(" C\r\n");
}

int main(void)
{
    board_init();
    /* 规格书要求上电后等待至少 1 s 越过不稳定状态。 */
    board_delay_ms(STARTUP_DELAY_MS);
    board_write("DHT11 Ready (PA0, 2000 ms)\r\n");

    uint32_t last_sample_ms = board_millis();
    report_sample();

    while (1) {
        uint32_t now_ms = board_millis();
        if (now_ms - last_sample_ms >= SAMPLE_PERIOD_MS) {
            last_sample_ms = now_ms;
            report_sample();
        }
        board_wait();
    }
}
