/* fram.h - FM25V02A 256 kbit (32 KB) SPI F-RAM on SPI1, CS = PB4. WP/HOLD tied high. */
#ifndef APP_FRAM_H
#define APP_FRAM_H

#include "../port.h"

#define FRAM_SIZE_BYTES  32768u

/* Read and check the 9-byte device ID (7F x6, C2, 22, 08). Clears any block protection. */
app_status_t fram_init(void);

/* Byte-addressed read/write. No write delay; writes are complete when the call returns. */
app_status_t fram_read(uint16_t addr, void *buf, size_t len);
app_status_t fram_write(uint16_t addr, const void *buf, size_t len);

#endif /* APP_FRAM_H */
