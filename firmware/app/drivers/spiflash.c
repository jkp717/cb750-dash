/* spiflash.c - W25Q128JV driver (single SPI, 24-bit addresses). */
#include "spiflash.h"

#define OP_WREN        0x06u
#define OP_RDSR1       0x05u
#define OP_READ        0x03u
#define OP_PP          0x02u
#define OP_SE_4K       0x20u
#define OP_BE_64K      0xD8u
#define OP_JEDEC_ID    0x9Fu
#define OP_RELEASE_PD  0xABu

#define SR1_BUSY 0x01u

static app_status_t cmd_only(uint8_t op)
{
    port_spi_select(PORT_CS_FLASH);
    app_status_t st = port_spi_xfer(&op, NULL, 1);
    port_spi_deselect(PORT_CS_FLASH);
    return st;
}

static app_status_t cmd_addr(uint8_t op, uint32_t addr)
{
    const uint8_t hdr[4] = { op, (uint8_t)(addr >> 16), (uint8_t)(addr >> 8), (uint8_t)addr };
    return port_spi_xfer(hdr, NULL, sizeof hdr);
}

app_status_t spiflash_init(void)
{
    app_status_t st = cmd_only(OP_RELEASE_PD);
    if (st != APP_OK) {
        return st;
    }
    /* tRES1 = 3 us; a millisecond tick boundary is plenty. */
    uint32_t t0 = port_millis();
    while ((uint32_t)(port_millis() - t0) < 2u) {
    }

    uint8_t tx[4] = { OP_JEDEC_ID, 0xFF, 0xFF, 0xFF };
    uint8_t rx[4];
    port_spi_select(PORT_CS_FLASH);
    st = port_spi_xfer(tx, rx, sizeof tx);
    port_spi_deselect(PORT_CS_FLASH);
    if (st != APP_OK) {
        return st;
    }
    if (rx[1] != 0xEF || rx[2] != 0x40 || rx[3] != 0x18) {
        port_log("flash: bad id %02X %02X %02X\r\n", rx[1], rx[2], rx[3]);
        return APP_ERR_ID;
    }
    return APP_OK;
}

app_status_t spiflash_read(uint32_t addr, void *buf, size_t len)
{
    if (buf == NULL || addr >= SPIFLASH_SIZE_BYTES || len > SPIFLASH_SIZE_BYTES - addr) {
        return APP_ERR_ARG;
    }
    if (len == 0) {
        return APP_OK;
    }
    port_spi_select(PORT_CS_FLASH);
    app_status_t st = cmd_addr(OP_READ, addr);
    if (st == APP_OK) {
        st = port_spi_xfer(NULL, (uint8_t *)buf, len);
    }
    port_spi_deselect(PORT_CS_FLASH);
    return st;
}

static app_status_t read_sr1(uint8_t *sr)
{
    uint8_t tx[2] = { OP_RDSR1, 0xFF };
    uint8_t rx[2] = { 0, 0 };
    port_spi_select(PORT_CS_FLASH);
    app_status_t st = port_spi_xfer(tx, rx, 2);
    port_spi_deselect(PORT_CS_FLASH);
    *sr = rx[1];
    return st;
}

/* For the start calls: APP_OK if idle, APP_ERR_BUSY if busy, or the SPI error if the read failed. */
static app_status_t check_idle(void)
{
    uint8_t sr;
    app_status_t st = read_sr1(&sr);
    if (st != APP_OK) {
        return st;
    }
    return (sr & SR1_BUSY) ? APP_ERR_BUSY : APP_OK;
}

bool spiflash_busy(void)
{
    uint8_t sr;
    /* A failed read counts as busy, so wait loops time out instead of carrying on. */
    return read_sr1(&sr) != APP_OK || (sr & SR1_BUSY) != 0u;
}

app_status_t spiflash_wait_ready(uint32_t timeout_ms)
{
    uint32_t t0 = port_millis();
    while (spiflash_busy()) {
        if ((uint32_t)(port_millis() - t0) > timeout_ms) {
            return APP_ERR_TIMEOUT;
        }
    }
    return APP_OK;
}

app_status_t spiflash_page_program_start(uint32_t addr, const void *buf, size_t len)
{
    if (buf == NULL || len == 0 || len > SPIFLASH_PAGE_BYTES || addr >= SPIFLASH_SIZE_BYTES ||
        (addr % SPIFLASH_PAGE_BYTES) + len > SPIFLASH_PAGE_BYTES) {
        return APP_ERR_ARG;
    }
    app_status_t st = check_idle(); /* a busy chip would ignore the command */
    if (st != APP_OK) {
        return st;
    }
    st = cmd_only(OP_WREN);
    if (st != APP_OK) {
        return st;
    }
    port_spi_select(PORT_CS_FLASH);
    st = cmd_addr(OP_PP, addr);
    if (st == APP_OK) {
        st = port_spi_xfer((const uint8_t *)buf, NULL, len);
    }
    port_spi_deselect(PORT_CS_FLASH);
    return st;
}

static app_status_t erase_start(uint8_t op, uint32_t addr, uint32_t align)
{
    if (addr >= SPIFLASH_SIZE_BYTES || (addr % align) != 0) {
        return APP_ERR_ARG;
    }
    app_status_t st = check_idle(); /* a busy chip would ignore the command */
    if (st != APP_OK) {
        return st;
    }
    st = cmd_only(OP_WREN);
    if (st != APP_OK) {
        return st;
    }
    port_spi_select(PORT_CS_FLASH);
    st = cmd_addr(op, addr);
    port_spi_deselect(PORT_CS_FLASH);
    return st;
}

app_status_t spiflash_sector_erase_start(uint32_t addr)
{
    return erase_start(OP_SE_4K, addr, SPIFLASH_SECTOR_BYTES);
}

app_status_t spiflash_block_erase_start(uint32_t addr)
{
    return erase_start(OP_BE_64K, addr, SPIFLASH_BLOCK_BYTES);
}

app_status_t spiflash_retry(spiflash_retry_t *r, app_status_t st, uint32_t now_ms, uint32_t timeout_ms)
{
    if (st != APP_ERR_BUSY) {
        r->waiting = false;
        return st;
    }
    if (!r->waiting) {
        r->waiting = true;
        r->start_ms = now_ms;
    } else if ((uint32_t)(now_ms - r->start_ms) > timeout_ms) {
        r->waiting = false;
        return APP_ERR_TIMEOUT;
    }
    return APP_ERR_BUSY;
}

app_status_t spiflash_write(uint32_t addr, const void *buf, size_t len)
{
    if (buf == NULL || addr >= SPIFLASH_SIZE_BYTES || len > SPIFLASH_SIZE_BYTES - addr) {
        return APP_ERR_ARG;
    }
    const uint8_t *p = (const uint8_t *)buf;
    while (len > 0) {
        size_t chunk = SPIFLASH_PAGE_BYTES - (addr % SPIFLASH_PAGE_BYTES);
        if (chunk > len) {
            chunk = len;
        }
        app_status_t st = spiflash_page_program_start(addr, p, chunk);
        if (st == APP_OK) {
            st = spiflash_wait_ready(SPIFLASH_PP_TIMEOUT_MS);
        }
        if (st != APP_OK) {
            return st;
        }
        addr += (uint32_t)chunk;
        p += chunk;
        len -= chunk;
    }
    return APP_OK;
}
