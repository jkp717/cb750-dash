/*
 * fake_port.c - host implementation of port.h for unit tests.
 * Emulates the FM25V02A on PORT_CS_FRAM (opcodes WREN/WRITE/READ/RDSR/WRSR/RDID) in RAM.
 * Also a W25Q128 (PORT_CS_FLASH) with 16 MB in RAM, and a flat MCP2518FD register space (see below).
 */
#include "fake_port.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

uint8_t g_fram[32768];
uint32_t g_fake_ms;
int g_fram_fail_reads;     /* if > 0, the next N FRAM transfers fail */
long g_fram_write_limit = -1; /* if >= 0, only this many more data bytes are written (power-cut emulation) */

static int s_cs = -1;
static uint8_t s_op;
static uint32_t s_pos;     /* bytes clocked since CS low */
static uint16_t s_addr;
static int s_wel;
static int s_fwel;          /* flash write-enable latch */
static uint32_t s_faddr;

static const uint8_t k_rdid[9] = { 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0xC2, 0x22, 0x08 };

void fake_port_reset(void)
{
    memset(g_fram, 0, sizeof g_fram);
    g_fake_ms = 0;
    g_fram_fail_reads = 0;
    g_fram_write_limit = -1;
    s_cs = -1;
    s_wel = 0;
}

void port_spi_select(port_cs_t cs)
{
    s_cs = (int)cs;
    s_pos = 0;
}

void port_spi_deselect(port_cs_t cs)
{
    (void)cs;
    if (s_cs == PORT_CS_FRAM && s_op == 0x02 && s_pos > 3) {
        s_wel = 0;
    }
    if (s_cs == PORT_CS_FLASH && (s_op == 0x02 || s_op == 0x20 || s_op == 0xD8) && s_pos > 3) {
        s_fwel = 0;
    }
    s_cs = -1;
}

static uint8_t fram_byte(uint8_t in)
{
    uint8_t out = 0xFF;
    if (s_pos == 0) {
        s_op = in;
        if (in == 0x06) {
            s_wel = 1;
        }
    } else {
        switch (s_op) {
        case 0x9F:
            out = (s_pos - 1 < 9) ? k_rdid[s_pos - 1] : 0x00;
            break;
        case 0x05:
            out = (uint8_t)(s_wel ? 0x02 : 0x00);
            break;
        case 0x03:
        case 0x02:
            if (s_pos == 1) {
                s_addr = (uint16_t)(in << 8);
            } else if (s_pos == 2) {
                s_addr |= in;
                s_addr &= 0x7FFF;
            } else if (s_op == 0x03) {
                out = g_fram[s_addr];
                s_addr = (s_addr + 1) & 0x7FFF;
            } else {
                if (s_wel && g_fram_write_limit != 0) {
                    g_fram[s_addr] = in;
                    if (g_fram_write_limit > 0) {
                        g_fram_write_limit--;
                    }
                }
                s_addr = (s_addr + 1) & 0x7FFF;
            }
            break;
        default:
            break;
        }
    }
    s_pos++;
    return out;
}

/*
 * Minimal MCP2518FD: a flat 4 KB register/RAM space. READ/WRITE with auto-increment.
 * Writing REQOP (CiCON byte 3) is reflected in OPMOD (byte 2) at once. Everything else is
 * plain memory, so tests preload status/UA registers to steer the driver.
 */
uint8_t g_mcp[4096];
uint32_t g_mcp_writes; /* count of WRITE instructions */
bool g_mcp_loopback;   /* TXQ TXREQ copies the frame into FIFO2 (internal loopback); UINC on FIFO2 empties it */
static uint8_t s_mcp_hdr[2];
static uint16_t s_mcp_addr;

void fake_mcp_reset(void)
{
    memset(g_mcp, 0, sizeof g_mcp);
    g_mcp[0xE01] = 0x04;  /* OSC.OSCRDY */
    g_mcp[0x002] = 0x80;  /* OPMOD = config */
    g_mcp_writes = 0;
    g_mcp_loopback = false;
}

static uint8_t mcp_byte(uint8_t in)
{
    uint8_t out = 0xFF;
    if (s_pos < 2) {
        s_mcp_hdr[s_pos] = in;
        if (s_pos == 1) {
            s_mcp_addr = (uint16_t)(((s_mcp_hdr[0] & 0x0F) << 8) | s_mcp_hdr[1]);
            if ((s_mcp_hdr[0] >> 4) == 0x2) {
                g_mcp_writes++;
            }
        }
    } else {
        uint8_t cmd = s_mcp_hdr[0] >> 4;
        if (cmd == 0x3) {
            out = g_mcp[s_mcp_addr];
        } else if (cmd == 0x2) {
            g_mcp[s_mcp_addr] = in;
            if (s_mcp_addr == 0x003) {
                g_mcp[0x002] = (uint8_t)((g_mcp[0x002] & 0x1F) | ((in & 0x07) << 5));
            }
            if (g_mcp_loopback && s_mcp_addr == 0x051 && (in & 0x02)) {
                uint16_t src = (uint16_t)(0x400u + ((g_mcp[0x058] | (g_mcp[0x059] << 8)) & 0x7FFu));
                uint16_t dst = (uint16_t)(0x400u + ((g_mcp[0x070] | (g_mcp[0x071] << 8)) & 0x7FFu));
                memmove(&g_mcp[dst], &g_mcp[src], 16);
                g_mcp[0x06C] |= 0x01; /* FIFO2 not empty */
            }
            if (g_mcp_loopback && s_mcp_addr == 0x069 && (in & 0x01)) {
                g_mcp[0x06C] &= (uint8_t)~0x01u;
            }
        }
        s_mcp_addr = (s_mcp_addr + 1) & 0x0FFF;
    }
    s_pos++;
    return out;
}

/*
 * W25Q128JV: JEDEC ID, release power-down, WREN, RDSR1 (busy while g_flash_busy), READ, PAGE PROGRAM (AND, wraps
 * in the page), 4K and 64K erase. g_flash_bad_addr >= 0 makes that byte always read 0x00 (a bad cell).
 * g_flash_fail_xfers > 0 makes the next N flash transfers fail.
 */
uint8_t g_flash[16u * 1024u * 1024u];
long g_flash_bad_addr = -1;
bool g_flash_busy;
int g_flash_fail_xfers;

void fake_flash_reset(void)
{
    memset(g_flash, 0xFF, sizeof g_flash);
    g_flash_bad_addr = -1;
    g_flash_busy = false;
    g_flash_fail_xfers = 0;
    s_fwel = 0;
}

static uint8_t flash_byte(uint8_t in)
{
    uint8_t out = 0xFF;
    if (s_pos == 0) {
        s_op = in;
        if (in == 0x06) {
            s_fwel = 1;
        }
    } else if (s_op == 0x9F) {
        static const uint8_t id[3] = { 0xEF, 0x40, 0x18 };
        out = (s_pos <= 3) ? id[s_pos - 1] : 0xFF;
    } else if (s_op == 0x05) {
        out = (uint8_t)((s_fwel ? 0x02 : 0x00) | (g_flash_busy ? 0x01 : 0x00));
    } else if (s_op == 0x03 || s_op == 0x02 || s_op == 0x20 || s_op == 0xD8) {
        if (s_pos <= 3) {
            s_faddr = ((s_faddr << 8) | in) & 0xFFFFFFu;
            if (s_pos == 3 && s_fwel && (s_op == 0x20 || s_op == 0xD8)) {
                uint32_t sz = (s_op == 0x20) ? 4096u : 65536u;
                memset(&g_flash[s_faddr & ~(sz - 1u)], 0xFF, sz);
            }
        } else if (s_op == 0x03) {
            out = ((long)s_faddr == g_flash_bad_addr) ? 0x00 : g_flash[s_faddr];
            s_faddr = (s_faddr + 1u) & 0xFFFFFFu;
        } else if (s_op == 0x02 && s_fwel) {
            g_flash[s_faddr] &= in;
            s_faddr = (s_faddr & ~0xFFu) | ((s_faddr + 1u) & 0xFFu);
        }
    }
    s_pos++;
    return out;
}

app_status_t port_spi_xfer(const uint8_t *tx, uint8_t *rx, size_t len)
{
    if (s_cs == PORT_CS_FRAM && g_fram_fail_reads > 0) {
        g_fram_fail_reads--;
        return APP_ERR;
    }
    if (s_cs == PORT_CS_FLASH && g_flash_fail_xfers > 0) {
        g_flash_fail_xfers--;
        return APP_ERR;
    }
    for (size_t i = 0; i < len; i++) {
        uint8_t in = tx ? tx[i] : 0xFF;
        uint8_t out = (s_cs == PORT_CS_FRAM)  ? fram_byte(in)
                    : (s_cs == PORT_CS_CAN)   ? mcp_byte(in)
                    : (s_cs == PORT_CS_FLASH) ? flash_byte(in)
                                              : 0xFF;
        if (rx) {
            rx[i] = out;
        }
    }
    return APP_OK;
}

/* Advances 1 ms per call so driver wait loops terminate. Tests that need a fixed time pass it explicitly. */
uint32_t port_millis(void)
{
    return g_fake_ms++;
}

uint32_t port_irq_save(void)
{
    return 0;
}

void port_irq_restore(uint32_t state)
{
    (void)state;
}

void port_log(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    printf("    [log] ");
    vprintf(fmt, ap);
    va_end(ap);
}
