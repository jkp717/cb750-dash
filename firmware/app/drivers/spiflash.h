/*
 * spiflash.h - W25Q128JV 16 MB SPI NOR flash on SPI1, CS = PB5. Single-SPI only (WP/HOLD tied high).
 *
 * Erase/program calls start the operation and return immediately (APP_ERR_BUSY if one is still
 * running); poll spiflash_busy()
 * from the task loop (sector erase can take up to ~400 ms, so don't block the sequencer).
 * The *_wait helpers block and are meant for bring-up/tests.
 */
#ifndef APP_SPIFLASH_H
#define APP_SPIFLASH_H

#include "../port.h"

#define SPIFLASH_SIZE_BYTES   (16u * 1024u * 1024u)
#define SPIFLASH_PAGE_BYTES   256u
#define SPIFLASH_SECTOR_BYTES 4096u
#define SPIFLASH_BLOCK_BYTES  65536u

/* Wake from power-down and check JEDEC ID EF 40 18. */
app_status_t spiflash_init(void);

app_status_t spiflash_read(uint32_t addr, void *buf, size_t len);

/* Program up to one page. addr..addr+len-1 must not cross a 256-byte page boundary. Starts and returns. */
app_status_t spiflash_page_program_start(uint32_t addr, const void *buf, size_t len);

/* Erase the 4 KB sector / 64 KB block containing addr (addr must be aligned). Starts and returns. */
app_status_t spiflash_sector_erase_start(uint32_t addr);
app_status_t spiflash_block_erase_start(uint32_t addr);

/* true while an erase/program is in progress (or if the status read fails). */
bool spiflash_busy(void);

/* Blocking helpers. */
app_status_t spiflash_wait_ready(uint32_t timeout_ms);
app_status_t spiflash_write(uint32_t addr, const void *buf, size_t len); /* any length, pre-erased area */

#endif /* APP_SPIFLASH_H */
