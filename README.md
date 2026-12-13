# BLE sensor node (nRF54L15 DK, Zephyr)

Battery-friendly sensor node built on the nRF54L15 DK with Zephyr (nRF Connect SDK v3.4.2).
It reads temperature and humidity from a Sensirion SHT30 over I2C using a **custom driver
written from the datasheet**, and publishes them over Bluetooth LE through a **custom GATT
service with notifications**.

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
| `ble_payload` | Packing a measurement into the BLE frame. No Zephyr. | Unit tests (no radio needed) |
| `sht30` | I2C commands, delays, reading the sensor | On the DK with a real sensor |
| `ble` | Bluetooth stack init and advertising | On the DK with a phone |
| `sensor_service` | GATT service, subscription flags, notifications | On the DK with a phone |

The rule used to decide: if a function depends only on its arguments and can be checked with
a calculator, it belongs in the core. Everything that needs the radio, a bus or the kernel is
a thin shell on top.

This follows the dual-targeting idea from James Grenning, *Test-Driven Development for
Embedded C* (chapter 5): keep logic independent of the hardware so it can be tested fast, and
test the hardware-facing "last inch" on the real board.

## BLE advertising

The node starts advertising right after boot as a **connectable** peripheral named `SHT30 Node`.

- `ble_init()` enables the Bluetooth stack (`bt_enable`) and starts advertising
  (`bt_le_adv_start` with `BT_LE_ADV_CONN_FAST_1`).
- The advertising packet carries the flags (LE general discoverable, BR/EDR not supported) and
  the complete device name: 15 of the 31 available bytes.
- The service UUID goes into the **scan response**, because a 128-bit UUID needs 18 bytes and
  would not fit alongside the name.
- Since nRF Connect SDK v3.0, advertising does not resume by itself after a disconnect. The
  `recycled` connection callback submits a work item to the system workqueue, and its handler
  restarts advertising. The Bluetooth API is never called directly from the callback.
- Kconfig: `CONFIG_BT`, `CONFIG_BT_PERIPHERAL`, `CONFIG_BT_DEVICE_NAME`.

## BLE GATT service

A custom 128-bit service with two characteristics, both `read` and `notify`:

| Attribute | UUID | Value |
|-----------|------|-------|
| Service | `BC9CF629-063E-4D24-8119-AED57ED9FB94` | — |
| Temperature | `BC9CF62A-063E-4D24-8119-AED57ED9FB94` | `int16`, 0.01 °C |
| Humidity | `BC9CF62B-063E-4D24-8119-AED57ED9FB94` | `uint16`, 0.01 %RH |

Both values are two bytes, little-endian. `F9 09` is `0x09F9` = 2553 = **25.53 °C**.

A client subscribes by writing `0x0001` to the CCC descriptor of a characteristic. The CCC
callback stores a flag, and `sensor_service_update()` checks that flag before calling
`bt_gatt_notify_uuid()`, so nothing is transmitted while nobody is listening. The shared
payload is guarded by a mutex, because the main loop writes it while the Bluetooth thread may
be reading it.

Notifications are currently sent once per second regardless of whether the value changed.
Sending only on a significant change is the next step.

![GATT service with notifications enabled](docs/ble_gatt_notify.PNG)

## Project layout

| Path | Purpose |
|------|---------|
| `src/main.c` | Application: init, read once per second, print, publish |
| `src/sht30.c`, `src/sht30.h` | I2C driver layer |
| `src/sht30_core.c`, `src/sht30_core.h` | Pure logic (CRC-8, frame parsing) |
| `src/ble.c`, `src/ble.h` | Bluetooth init, advertising, restart after disconnect |
| `src/ble_payload.c`, `src/ble_payload.h` | Pure logic (packing a measurement into 4 bytes) |
| `src/sensor_service.c`, `src/sensor_service.h` | Custom GATT service and notifications |
| `boards/nrf54l15dk_nrf54l15_cpuapp.overlay` | I2C pins and the SHT30 node |
| `dts/bindings/nyxano,sht30.yaml` | Devicetree binding for the sensor |
| `tests/sht30/` | ZTest unit tests for `sht30_core` and `ble_payload` |
| `docs/` | Screenshots |
| `prj.conf`, `CMakeLists.txt` | Kconfig and build configuration |

## Build and flash

1. Open the project in VS Code with the nRF Connect extension.
2. Add a build configuration for `nrf54l15dk/nrf54l15/cpuapp`.
3. Build (use **Pristine Build** after adding or removing files, overlays or bindings).
4. Flash.
5. Open the second serial port of the DK (115200 baud) to see the output.
6. Open nRF Connect for Mobile, scan, and connect to `SHT30 Node`.
7. Expand the `BC9CF629-…` service and enable notifications on both characteristics
   (or write `0100` to each CCC descriptor). The values update once per second.

## Example output

```
Bluetooth initialized
T = 25.53 C, RH = 45.18 %
T = 25.53 C, RH = 45.12 %
```

![Sensor output](docs/sht30_logs.png)

## Tests

Unit tests cover the pure logic. They need no sensor, no I2C bus and no radio.

`sht30_core`:

| Test | Checks |
|------|--------|
| `test_crc8_datasheet_vector` | CRC of `0xBE 0xEF` equals `0x92` (datasheet vector) |
| `test_parse_valid_frame` | known frame gives 24.11 °C and 64.80 %RH |
| `test_parse_corrupted_frame_returns_eio` | bad temperature data (first CRC mismatch) is rejected with `-EIO` |
| `test_parse_bad_humidity_crc_returns_eio` | bad humidity CRC (second CRC mismatch) is rejected with `-EIO` |

`ble_payload`:

| Test | Checks |
|------|--------|
| `test_pack_positive_values_little_endian` | 2411 and 6480 give `6B 09 50 19` |
| `test_pack_negative_temperature_twos_complement` | −12.34 °C is encoded as `2E FB` |
| `test_pack_int16_min_boundary_is_accepted` | −327.68 °C is still in range |
| `test_pack_temperature_too_large_returns_einval` | a value above `INT16_MAX` is rejected |
| `test_pack_negative_humidity_returns_einval` | a negative humidity is rejected |
| `test_pack_error_leaves_output_untouched` | the output buffer is not modified on error |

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
- [x] Custom GATT service with notifications
- [ ] Notify only on a significant change
- [ ] Power consumption measurement
- [ ] Unit tests on `native_sim` with Twister
- [ ] CI (GitHub Actions)

## Troubleshooting

| Symptom | Likely cause |
|---------|--------------|
| `sht30 init failed: -5` | No ACK from the sensor: check SDA/SCL wiring, 3.3 V supply, I2C address in the overlay |
| `read failed: -5` | I2C error or CRC mismatch on the received frame |
| Build does not pick up new files | Run **Pristine Build** |
| `Bluetooth init failed (err ...)` | Check `CONFIG_BT` and `CONFIG_BT_PERIPHERAL` in the main `prj.conf` and in `build/.../zephyr/.config` |
| Device does not reappear after a disconnect | Advertising was not restarted: check the `recycled` callback and the work item in `ble.c` |
| The service is not visible in the phone app | The UUID is in the scan response, so the app must be scanning actively, not only listening |
| Values do not update after subscribing | The CCC descriptor must hold `01-00`; check the CCC callback and the flag used in `sensor_service_update()` |
| VS Code warns "CONFIG_BT missing" although the build works | The active build configuration is the wrong one; select `ble-sensor-node` in the nRF Connect panel |

## Notes

- The DK exposes two virtual serial ports. The application console is the second one.
- P1.02 and P1.03 are NFC pins and are not used for I2C.
- iOS hides the Bluetooth address of a device, so the screenshots show no address.