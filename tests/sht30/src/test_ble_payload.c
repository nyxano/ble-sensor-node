#include <zephyr/ztest.h>
#include <errno.h>

#include "ble_payload.h"

ZTEST_SUITE(ble_payload, NULL, NULL, NULL, NULL, NULL);

ZTEST(ble_payload, test_pack_positive_values_little_endian)
{
    const uint8_t expected[BLE_PAYLOAD_LEN] = {0x6B, 0x09, 0x50, 0x19};
    uint8_t out[BLE_PAYLOAD_LEN] = {0};

    int ret = ble_payload_pack(2411, 6480, out);

    zassert_equal(ret, 0, "ret = %d", ret);
    zassert_mem_equal(out, expected, BLE_PAYLOAD_LEN, "wrong bytes");
}

ZTEST(ble_payload, test_pack_negative_temperature_twos_complement)
{
    const uint8_t expected[BLE_PAYLOAD_LEN] = {0x2E, 0xFB, 0x50, 0x19};
    uint8_t out[BLE_PAYLOAD_LEN] = {0};

    int ret = ble_payload_pack(-1234, 6480, out);

    zassert_equal(ret, 0, "ret = %d", ret);
    zassert_mem_equal(out, expected, BLE_PAYLOAD_LEN, "wrong bytes");
}

ZTEST(ble_payload, test_pack_int16_min_boundary_is_accepted)
{
    const uint8_t expected[BLE_PAYLOAD_LEN] = {0x00, 0x80, 0x50, 0x19};
    uint8_t out[BLE_PAYLOAD_LEN] = {0};

    int ret = ble_payload_pack(-32768, 6480, out);

    zassert_equal(ret, 0, "ret = %d", ret);
    zassert_mem_equal(out, expected, BLE_PAYLOAD_LEN, "wrong bytes");
}

ZTEST(ble_payload, test_pack_temperature_too_large_returns_einval)
{
    uint8_t out[BLE_PAYLOAD_LEN] = {0};

    zassert_equal(ble_payload_pack(40000, 6480, out), -EINVAL);
}

ZTEST(ble_payload, test_pack_negative_humidity_returns_einval)
{
    uint8_t out[BLE_PAYLOAD_LEN] = {0};

    zassert_equal(ble_payload_pack(2411, -1, out), -EINVAL);
}

ZTEST(ble_payload, test_pack_error_leaves_output_untouched)
{
    const uint8_t untouched[BLE_PAYLOAD_LEN] = {0xAA, 0xAA, 0xAA, 0xAA};
    uint8_t out[BLE_PAYLOAD_LEN] = {0xAA, 0xAA, 0xAA, 0xAA};

    (void)ble_payload_pack(40000, 6480, out);

    zassert_mem_equal(out, untouched, BLE_PAYLOAD_LEN, "output was modified on error");
}