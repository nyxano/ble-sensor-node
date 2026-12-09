#include "ble_payload.h"

#include <errno.h>
#include <stddef.h>

int ble_payload_pack(int32_t temp_c100, int32_t rh_c100, uint8_t out[BLE_PAYLOAD_LEN])
{
    if (out == NULL) {
        return -EINVAL;
    }
    if (temp_c100 < INT16_MIN || temp_c100 > INT16_MAX) {
        return -EINVAL;
    }
    if (rh_c100 < 0 || rh_c100 > UINT16_MAX) {
        return -EINVAL;
    }

    uint16_t t  = (uint16_t)temp_c100;
    uint16_t rh = (uint16_t)rh_c100;

    out[0] = (uint8_t)(t & 0xFF);
    out[1] = (uint8_t)(t >> 8);
    out[2] = (uint8_t)(rh & 0xFF);
    out[3] = (uint8_t)(rh >> 8);

    return 0;
}