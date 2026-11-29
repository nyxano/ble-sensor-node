#include <zephyr/kernel.h>
#include <zephyr/drivers/i2c.h>
#include <errno.h>
#include "sht30.h"
#include "sht30_core.h"

static const struct i2c_dt_spec sht = I2C_DT_SPEC_GET(DT_NODELABEL(sht30));

static int sht30_read_raw(uint8_t buf[6])
{
    uint8_t meas_cmd[2] = { 0x24, 0x00 };   /* single shot, high repeatability, no clock stretching */

    int ret = i2c_write_dt(&sht, meas_cmd, sizeof(meas_cmd));
    if (ret < 0) {
        return ret;
    }

    k_msleep(20);                           /* measurement takes up to 15 ms */

    return i2c_read_dt(&sht, buf, 6);
}

int sht30_init(void)
{
    if (!device_is_ready(sht.bus)) {
        return -ENODEV;
    }

    uint8_t reset_cmd[2] = { 0x30, 0xA2 };  /* soft reset */

    int ret = i2c_write_dt(&sht, reset_cmd, sizeof(reset_cmd));
    if (ret < 0) {
        return ret;
    }

    k_msleep(2);                            /* sensor needs up to 1 ms after reset */

    return 0;
}

int sht30_read(int32_t *temp_c100, int32_t *rh_c100)
{
    uint8_t buf[6];

    int ret = sht30_read_raw(buf);
    if (ret < 0) {
        return ret;
    }

    return sht30_parse_frame(buf, temp_c100, rh_c100);
}