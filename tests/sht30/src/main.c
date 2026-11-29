#include <zephyr/ztest.h>
#include "sht30_core.h"
#include <errno.h>

ZTEST_SUITE(sht30_core, NULL, NULL, NULL, NULL, NULL);

ZTEST(sht30_core, test_crc8_datasheet_vector)
{
    const uint8_t data[2] = { 0xBE, 0xEF };

    zassert_equal(sht30_crc8(data, 2), 0x92, "CRC mismatch");
}

ZTEST(sht30_core, test_parse_valid_frame)
{
    const uint8_t frame[6] = { 0x65, 0x19, 0x68, 0xA5, 0xE6, 0x6E };
    int32_t t, rh;

    int ret = sht30_parse_frame(frame, &t, &rh);

    zassert_equal(ret, 0, "parse failed");
    zassert_equal(t, 2411, "temperature wrong");
    zassert_equal(rh, 6480, "humidity wrong");
}

ZTEST(sht30_core, test_parse_corrupted_frame_returns_eio)
{
    const uint8_t frame[6] = { 0x64, 0x19, 0x68, 0xA5, 0xE6, 0x6E };
    int32_t t, rh;

    int ret = sht30_parse_frame(frame, &t, &rh);

    zassert_equal(ret, -EIO, "corrupted frame should return -EIO");
}

ZTEST(sht30_core, test_parse_bad_humidity_crc_returns_eio)
{
    const uint8_t frame[6] = { 0x65, 0x19, 0x68, 0xA5, 0xE6, 0x6F };
    int32_t t, rh;

    int ret = sht30_parse_frame(frame, &t, &rh);

    zassert_equal(ret, -EIO, "corrupted frame (second CRC) should return -EIO");
}