#include "sht30_core.h"
#include <errno.h>


uint8_t sht30_crc8(const uint8_t *data, size_t len)
{
    uint8_t crc = 0xFF;

    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];

        for (int bit = 0; bit < 8; bit++) {
            if (crc & 0x80) {
                crc = (uint8_t)((crc << 1) ^ 0x31);
            } else {
                crc = (uint8_t)(crc << 1);
            }
        }
    }

    return crc;
}

int sht30_parse_frame(const uint8_t buf[6], int32_t *temp_c100, int32_t *rh_c100)
{
    if (sht30_crc8(&buf[0], 2) != buf[2] || sht30_crc8(&buf[3], 2) != buf[5]) {
        return -EIO;
    }

    uint16_t raw_t  = ((uint16_t)buf[0] << 8) | buf[1];
    uint16_t raw_rh = ((uint16_t)buf[3] << 8) | buf[4];

    *temp_c100 = -4500 + (int32_t)((17500 * (int64_t)raw_t) / 65535);
    *rh_c100   = (int32_t)((10000 * (int64_t)raw_rh) / 65535);

    return 0;
}

