#ifndef BLE_PAYLOAD_H
#define BLE_PAYLOAD_H

#include <stdint.h>

#define BLE_PAYLOAD_LEN 4

/**
 * Pack a measurement into the BLE payload (pure logic, no Zephyr dependencies).
 *
 * Layout (little-endian):
 *   out[0..1]  temperature, int16,  0.01 degC
 *   out[2..3]  humidity,    uint16, 0.01 %RH
**/
int ble_payload_pack(int32_t temp_c100, int32_t rh_c100, uint8_t out[BLE_PAYLOAD_LEN]);

#endif