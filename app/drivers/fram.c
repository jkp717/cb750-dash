/* fram.c - FM25V02A driver. Datasheet 001-90865 Rev *I. */
#include "fram.h"

#include <string.h>

#define OP_WREN  0x06u
#define OP_WRSR  0x01u
#define OP_RDSR  0x05u
#define OP_READ  0x03u
#define OP_WRITE 0x02u
#define OP_RDID  0x9Fu

/* Bytes 0..7 are fixed; byte 8 holds the die revision in bits 5..3, so it is masked. */
static const uint8_t k_id[9] = { 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0xC2, 0x22, 0x08 };
#define ID_BYTE8_MASK 0xC7u

static app_status_t cmd_only(uint8_t op)
{
    port_spi_select(PORT_CS_FRAM);
    app_status_t st = port_spi_xfer(&op, NULL, 1);
    port_spi_deselect(PORT_CS_FRAM);
    return st;
}

static app_status_t cmd_addr(uint8_t op, uint16_t addr)
{
    const uint8_t hdr[3] = { op, (uint8_t)(addr >> 8), (uint8_t)addr };
    return port_spi_xfer(hdr, NULL, sizeof hdr);
}

app_status_t fram_init(void)
{
    uint8_t tx[10] = { OP_RDID };
    uint8_t rx[10];
    memset(&tx[1], 0xFF, sizeof tx - 1);

    port_spi_select(PORT_CS_FRAM);
    app_status_t st = port_spi_xfer(tx, rx, sizeof tx);
    port_spi_deselect(PORT_CS_FRAM);
    if (st != APP_OK) {
        return st;
    }
    const uint8_t *id = &rx[1];
    if (memcmp(id, k_id, 8) != 0 || (id[8] & ID_BYTE8_MASK) != (k_id[8] & ID_BYTE8_MASK)) {
        port_log("fram: bad id %02X %02X %02X %02X %02X %02X %02X %02X %02X\r\n",
                 id[0], id[1], id[2], id[3], id[4], id[5], id[6], id[7], id[8]);
        return APP_ERR_ID;
    }

    /* Clear BP1/BP0 and WPEN in case the part shipped or was left protected. */
    uint8_t sr_tx[2] = { OP_RDSR, 0xFF };
    uint8_t sr_rx[2];
    port_spi_select(PORT_CS_FRAM);
    st = port_spi_xfer(sr_tx, sr_rx, 2);
    port_spi_deselect(PORT_CS_FRAM);
    if (st != APP_OK) {
        return st;
    }
    if (sr_rx[1] & 0x8Cu) {
        if ((st = cmd_only(OP_WREN)) != APP_OK) {
            return st;
        }
        const uint8_t wrsr[2] = { OP_WRSR, 0x00 };
        port_spi_select(PORT_CS_FRAM);
        st = port_spi_xfer(wrsr, NULL, 2);
        port_spi_deselect(PORT_CS_FRAM);
    }
    return st;
}

app_status_t fram_read(uint16_t addr, void *buf, size_t len)
{
    if (buf == NULL || (uint32_t)addr + len > FRAM_SIZE_BYTES) {
        return APP_ERR_ARG;
    }
    if (len == 0) {
        return APP_OK;
    }
    port_spi_select(PORT_CS_FRAM);
    app_status_t st = cmd_addr(OP_READ, addr);
    if (st == APP_OK) {
        st = port_spi_xfer(NULL, (uint8_t *)buf, len);
    }
    port_spi_deselect(PORT_CS_FRAM);
    return st;
}

app_status_t fram_write(uint16_t addr, const void *buf, size_t len)
{
    if (buf == NULL || (uint32_t)addr + len > FRAM_SIZE_BYTES) {
        return APP_ERR_ARG;
    }
    if (len == 0) {
        return APP_OK;
    }
    app_status_t st = cmd_only(OP_WREN); /* WEL clears itself when CS rises after WRITE */
    if (st != APP_OK) {
        return st;
    }
    port_spi_select(PORT_CS_FRAM);
    st = cmd_addr(OP_WRITE, addr);
    if (st == APP_OK) {
        st = port_spi_xfer((const uint8_t *)buf, NULL, len);
    }
    port_spi_deselect(PORT_CS_FRAM);
    return st;
}
