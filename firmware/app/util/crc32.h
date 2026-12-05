/* crc32.h - CRC-32 (IEEE 802.3, reflected, poly 0xEDB88320, init/xorout 0xFFFFFFFF). */
#ifndef APP_CRC32_H
#define APP_CRC32_H

#include <stddef.h>
#include <stdint.h>

/* One-shot CRC of a buffer. crc32("123456789") == 0xCBF43926. */
uint32_t crc32(const void *data, size_t len);

/* Incremental: start with crc = 0, feed chunks, result is the same as one-shot. */
uint32_t crc32_update(uint32_t crc, const void *data, size_t len);

#endif /* APP_CRC32_H */
