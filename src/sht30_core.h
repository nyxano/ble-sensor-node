#ifndef SHT30_CORE_H
#define SHT30_CORE_H

#include <stddef.h>
#include <stdint.h>

/* CRC-8 as in SHT3x datasheet: polynomial 0x31, init 0xFF. */
uint8_t sht30_crc8(const uint8_t *data, size_t len);

/* Validate a 6-byte frame (T hi, T lo, CRC, RH hi, RH lo, CRC) and convert it.
 * Values are in hundredths (2590 = 25.90 C). Returns 0 on success, -EIO on CRC mismatch. */
int sht30_parse_frame(const uint8_t buf[6], int32_t *temp_c100, int32_t *rh_c100);

#endif