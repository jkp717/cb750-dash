/*
 * port.h - hardware hooks the app modules need.
 *
 * Implemented once in the CubeIDE project (e.g. Core/Src/port_stm32.c) on top of HAL.
 * Everything in app/ uses only these, so it can also be built and tested on a PC.
 *
 * Concurrency rule: SPI is only used from task (sequencer) context, never from an ISR.
 * ISRs only record timestamps / set flags. With the cooperative sequencer that means the
 * shared SPI1 bus needs no mutex.
 */
#ifndef APP_PORT_H
#define APP_PORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Return codes used by all app modules. */
typedef enum {
    APP_OK = 0,
    APP_ERR = -1,          /* generic failure */
    APP_ERR_ID = -2,       /* device ID mismatch */
    APP_ERR_TIMEOUT = -3,
    APP_ERR_ARG = -4,
    APP_ERR_CRC = -5,
    APP_ERR_EMPTY = -6,    /* no valid record found */
    APP_ERR_BUSY = -7,     /* device busy with an earlier operation */
} app_status_t;

/* Chip selects on SPI1. */
typedef enum {
    PORT_CS_CAN = 0,   /* PA4  MCP2518FD */
    PORT_CS_FRAM,      /* PB4  FM25V02A  */
    PORT_CS_FLASH,     /* PB5  W25Q128JV */
} port_cs_t;

/* Drive the chip select low / high. */
void port_spi_select(port_cs_t cs);
void port_spi_deselect(port_cs_t cs);

/*
 * Full-duplex transfer of len bytes while CS is held.
 * tx == NULL: send 0xFF. rx == NULL: discard received bytes.
 */
app_status_t port_spi_xfer(const uint8_t *tx, uint8_t *rx, size_t len);

/* Free-running millisecond tick (HAL_GetTick). */
uint32_t port_millis(void);

/* Critical section for data shared with ISRs. Nesting-safe (returns previous PRIMASK). */
uint32_t port_irq_save(void);
void port_irq_restore(uint32_t state);

/* Debug log over USART1 TX (printf-style). May be a no-op. */
void port_log(const char *fmt, ...);

#endif /* APP_PORT_H */
