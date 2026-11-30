# BLE sensor node (nRF54L15 DK, Zephyr)

Battery-friendly sensor node built on the nRF54L15 DK with Zephyr (nRF Connect SDK v3.4.2).
It reads temperature and humidity from a Sensirion SHT30 over I2C using a **custom driver
written from the datasheet**. The node advertises over Bluetooth LE as `SHT30 Node`; the next
stage adds a custom GATT service with notifications.

## Hardware

- nRF54L15 DK (PCA10156 v1.0.0)
- SHT30 breakout module (I2C address `0x44`)

| SHT30 | DK |
|-------|----|
| SCL   | P1.11 |
| SDA   | P1.12 |
| VCC   | VDD (3.3 V) |
| GND   | GND |

The DK supply is set to **3.3 V** in the nRF Connect Board Configurator (the default is 1.8 V).
Internal pull-ups are enabled on both I2C lines.

## Software

The driver talks to the sensor directly over I2C (`i2c22` in the Devicetree):

- soft reset (`0x30A2`)
- single-shot measurement, high repeatability, clock stretching disabled (`0x2400`)
- 6-byte response: temperature, CRC, humidity, CRC
- CRC-8 check (polynomial `0x31`, init `0xFF`) on both values
- results in hundredths (`2590` = 25.90 °C) using integer math only, no floating point

### Design: pure logic is separated from hardware access

| Module | Role | How it is tested |
|--------|------|------------------|
| `sht30_core` | CRC, frame validation, conversion. No Zephyr drivers. | Unit tests (no sensor needed) |
| `sht30` | I2C commands, delays, reading the sensor | On the DK with a real sensor |
| `ble` | Bluetooth stack init and advertising (thin hardware layer) | On the DK with a phone |

This follows the dual-targeting idea from James Grenning, *Test-Driven Development for
Embedded C* (chapter 5): keep logic independent of the hardware so it can be tested fast, and
test the hardware-facing "last inch" on the real board.

## BLE advertising

The node starts advertising right after boot as a **connectable** peripheral named `SHT30 Node`.

- `ble_init()` enables the Bluetooth stack (`bt_enable`) and starts advertising
  (`bt_le_adv_start` with `BT_LE_ADV_CONN_FAST_1`).
- The advertising packet (`ad[]`) contains the flags (LE general discoverable, BR/EDR not
  supported) and the complete device name, 15 of the 31 available bytes.
- Since nRF Connect SDK v3.0, advertising does not resume by itself after a disconnect. The
  `recycled` connection callback submits a work item to the system workqueue, and its handler
  restarts advertising. The Bluetooth API is not called directly from the callback.
- Kconfig: `CONFIG_BT`, `CONFIG_BT_PERIPHERAL`, `CONFIG_BT_DEVICE_NAME`.

Seen from a phone (nRF Connect for Mobile, iOS). About 32.5 ms between advertising packets:

![SHT30 Node in nRF Connect for Mobile](docs/sht30_node_logs.PNG)

## Project layout

| Path | Purpose |
|------|---------|
| `src/main.c` | Application: init, read once per second, print |
| `src/sht30.c`, `src/sht30.h` | I2C driver layer |
| `src/sht30_core.c`, `src/sht30_core.h` | Pure logic (CRC-8, frame parsing) |
| `src/ble.c`, `src/ble.h` | Bluetooth init, advertising, restart after disconnect |
| `boards/nrf54l15dk_nrf54l15_cpuapp.overlay` | I2C pins and the SHT30 node |
| `dts/bindings/nyxano,sht30.yaml` | Devicetree binding for the sensor |
| `tests/sht30/` | ZTest unit tests for `sht30_core` |
| `docs/` | Screenshots |
| `prj.conf`, `CMakeLists.txt` | Kconfig and build configuration |

## Build and flash

1. Open the project in VS Code with the nRF Connect extension.
2. Add a build configuration for `nrf54l15dk/nrf54l15/cpuapp`.
3. Build (use **Pristine Build** after adding or removing files, overlays or bindings).
4. Flash.
5. Open the second serial port of the DK (115200 baud) to see the output.
6. Open nRF Connect for Mobile on a phone, scan, and look for `SHT30 Node`.

## Example output

```
Bluetooth initialized
T = 25.90 C, RH = 53.20 %
T = 25.91 C, RH = 53.18 %
```

![Sensor output](docs/sht30_logs.png)

## Tests

Unit tests cover the pure logic in `sht30_core`. They need no sensor or I2C bus.

| Test | Checks |
|------|--------|
| `test_crc8_datasheet_vector` | CRC of `0xBE 0xEF` equals `0x92` (datasheet vector) |
| `test_parse_valid_frame` | known frame gives 24.11 °C and 64.80 %RH |
| `test_parse_corrupted_frame_returns_eio` | bad temperature data (first CRC mismatch) is rejected with `-EIO` |
| `test_parse_corrupted_frame_returns_eio_second_CRC` | bad humidity CRC (second CRC mismatch) is rejected with `-EIO` |

Run on the DK: add `tests/sht30` as a separate application, build it for
`nrf54l15dk/nrf54l15/cpuapp`, flash, and read the result on the second serial port.

![ZTest results](docs/test_logv2.png)

## Status

- [x] Environment and first build (blinky)
- [x] Devicetree overlay and alias
- [x] SHT30 node, binding and I2C ACK
- [x] CRC-8 and temperature/humidity read
- [x] Driver split into `sht30.c` / `sht30.h`
- [x] Pure logic split into `sht30_core`
- [x] Unit tests (ZTest on the DK)
- [x] BLE advertising (connectable, restarts after disconnect)
- [ ] Unit tests on `native_sim` with Twister
- [ ] Custom GATT service with notifications

## Troubleshooting

| Symptom | Likely cause |
|---------|--------------|
| `sht30 init failed: -5` | No ACK from the sensor: check SDA/SCL wiring, 3.3 V supply, I2C address in the overlay |
| `read failed: -5` | I2C error or CRC mismatch on the received frame |
| Build does not pick up new files | Run **Pristine Build** |
| `Bluetooth init failed (err ...)` | Check `CONFIG_BT` and `CONFIG_BT_PERIPHERAL` in the main `prj.conf` and in `build/.../zephyr/.config` |
| Device does not reappear after a disconnect | Advertising was not restarted: check the `recycled` callback and the work item in `ble.c` |

## Notes

- The DK exposes two virtual serial ports. The application console is the second one.
- P1.02 and P1.03 are NFC pins and are not used for I2C.
- iOS hides the Bluetooth address of a device, so the screenshot shows no address.