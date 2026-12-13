#include <zephyr/kernel.h>
#include <zephyr/bluetooth/bluetooth.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/sys/printk.h>
#include "sensor_service.h"

#include "ble.h"
#include "sensor_service.h"

static const struct bt_data ad[] = {
    BT_DATA_BYTES(BT_DATA_FLAGS, (BT_LE_AD_GENERAL | BT_LE_AD_NO_BREDR)),
    BT_DATA(BT_DATA_NAME_COMPLETE, CONFIG_BT_DEVICE_NAME,
            sizeof(CONFIG_BT_DEVICE_NAME) - 1),
};

static const struct bt_data sd[] = {
    BT_DATA_BYTES(BT_DATA_UUID128_ALL, BT_UUID_SENSOR_SVC_VAL),
};

static int adv_start_now(void)
{
    int err = bt_le_adv_start(BT_LE_ADV_CONN_FAST_1, ad, ARRAY_SIZE(ad), sd, ARRAY_SIZE(sd));
    if (err) {
        printk("Advertising failed to start (err %d)\n", err);
    }
    return err;
}

static void adv_work_handler(struct k_work *work)
{
    ARG_UNUSED(work);
    (void)adv_start_now();
}
static K_WORK_DEFINE(adv_work, adv_work_handler);

static void on_recycled(void)
{
    k_work_submit(&adv_work);   
}

BT_CONN_CB_DEFINE(conn_callbacks) = {
    .recycled = on_recycled,
};

int ble_init(void)
{
    int err = bt_enable(NULL);
    if (err) {
        printk("Bluetooth init failed (err %d)\n", err);
        return err;
    }
    printk("Bluetooth initialized\n");

    return adv_start_now();   /* first advertising */
}