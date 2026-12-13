#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/gatt.h>
#include <zephyr/bluetooth/uuid.h>
#include <errno.h>
#include <string.h>

#include "ble_payload.h"
#include "sensor_service.h"

static uint8_t payload[BLE_PAYLOAD_LEN];
static K_MUTEX_DEFINE(payload_lock);
static bool notify_temp_enabled;
static bool notify_rh_enabled;

static void temp_ccc_changed(const struct bt_gatt_attr *attr, uint16_t value)
{
    ARG_UNUSED(attr);
    notify_temp_enabled = (value == BT_GATT_CCC_NOTIFY);
}

static void rh_ccc_changed(const struct bt_gatt_attr *attr, uint16_t value)
{
    ARG_UNUSED(attr);
    notify_rh_enabled = (value == BT_GATT_CCC_NOTIFY);
}

static ssize_t read_value(struct bt_conn *conn, const struct bt_gatt_attr *attr,
                          void *buf, uint16_t len, uint16_t offset, size_t idx)
{
    uint8_t snap[2];

    k_mutex_lock(&payload_lock, K_FOREVER);
    memcpy(snap, &payload[idx], sizeof(snap));
    k_mutex_unlock(&payload_lock);

    return bt_gatt_attr_read(conn, attr, buf, len, offset, snap, sizeof(snap));
}

static ssize_t read_temp(struct bt_conn *conn, const struct bt_gatt_attr *attr,
                         void *buf, uint16_t len, uint16_t offset)
{
    return read_value(conn, attr, buf, len, offset, 0);
}

static ssize_t read_rh(struct bt_conn *conn, const struct bt_gatt_attr *attr,
                       void *buf, uint16_t len, uint16_t offset)
{
    return read_value(conn, attr, buf, len, offset, 2);
}

BT_GATT_SERVICE_DEFINE(sensor_svc,
    BT_GATT_PRIMARY_SERVICE(BT_UUID_SENSOR_SVC),
    BT_GATT_CHARACTERISTIC(BT_UUID_SENSOR_TEMP,
                           BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY,
                           BT_GATT_PERM_READ, read_temp, NULL, NULL),
    BT_GATT_CCC(temp_ccc_changed, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
    BT_GATT_CHARACTERISTIC(BT_UUID_SENSOR_RH,
                           BT_GATT_CHRC_READ | BT_GATT_CHRC_NOTIFY,
                           BT_GATT_PERM_READ, read_rh, NULL, NULL),
    BT_GATT_CCC(rh_ccc_changed, BT_GATT_PERM_READ | BT_GATT_PERM_WRITE),
);

int sensor_service_update(int32_t temp_c100, int32_t rh_c100)
{
    uint8_t snap[BLE_PAYLOAD_LEN];

    k_mutex_lock(&payload_lock, K_FOREVER);
    int err = ble_payload_pack(temp_c100, rh_c100, payload);
    if (err == 0) {
        memcpy(snap, payload, sizeof(snap));
    }
    k_mutex_unlock(&payload_lock);

    if (err) {
        return err;
    }

    if (notify_temp_enabled) {
        err = bt_gatt_notify_uuid(NULL, BT_UUID_SENSOR_TEMP, sensor_svc.attrs, &snap[0], 2);
        if (err && err != -ENOTCONN) {
            return err;
        }
    }
    if (notify_rh_enabled) {
        err = bt_gatt_notify_uuid(NULL, BT_UUID_SENSOR_RH, sensor_svc.attrs, &snap[2], 2);
        if (err && err != -ENOTCONN) {
            return err;
        }
    }

    return 0;
}