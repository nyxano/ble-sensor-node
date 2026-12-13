#ifndef SENSOR_SERVICE_H
#define SENSOR_SERVICE_H

#include <stdint.h>
#include <zephyr/bluetooth/uuid.h>

#define BT_UUID_SENSOR_SVC_VAL  BT_UUID_128_ENCODE(0xbc9cf629, 0x063e, 0x4d24, 0x8119, 0xaed57ed9fb94)
#define BT_UUID_SENSOR_TEMP_VAL BT_UUID_128_ENCODE(0xbc9cf62a, 0x063e, 0x4d24, 0x8119, 0xaed57ed9fb94)
#define BT_UUID_SENSOR_RH_VAL   BT_UUID_128_ENCODE(0xbc9cf62b, 0x063e, 0x4d24, 0x8119, 0xaed57ed9fb94)

#define BT_UUID_SENSOR_SVC  BT_UUID_DECLARE_128(BT_UUID_SENSOR_SVC_VAL)
#define BT_UUID_SENSOR_TEMP BT_UUID_DECLARE_128(BT_UUID_SENSOR_TEMP_VAL)
#define BT_UUID_SENSOR_RH   BT_UUID_DECLARE_128(BT_UUID_SENSOR_RH_VAL)

/** Store a new measurement and notify subscribed clients. 0 on success, <0 on error. */
int sensor_service_update(int32_t temp_c100, int32_t rh_c100);

#endif