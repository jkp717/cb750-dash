/* mcp2518fd.c - MCP2518FD driver. Register/bit references: DS20006027B. */
#include "mcp2518fd.h"

#include <string.h>

/* ---- SPI instructions (4-bit command + 12-bit address, big-endian) ------------------------ */
#define CMD_RESET 0x0u
#define CMD_WRITE 0x2u
#define CMD_READ  0x3u

/* ---- SFRs ---------------------------------------------------------------------------------- */
#define REG_CON      0x000u
#define REG_NBTCFG   0x004u
#define REG_DBTCFG   0x008u
#define REG_TDC      0x00Cu
#define REG_INT      0x01Cu
#define REG_RXOVIF   0x028u
#define REG_TREC     0x034u
#define REG_BDIAG1   0x03Cu
#define REG_TXQCON   0x050u
#define REG_TXQSTA   0x054u
#define REG_TXQUA    0x058u
#define REG_FIFOCON(m) ((uint16_t)(0x05Cu + 12u * ((m) - 1u)))
#define REG_FIFOSTA(m) ((uint16_t)(0x060u + 12u * ((m) - 1u)))
#define REG_FIFOUA(m)  ((uint16_t)(0x064u + 12u * ((m) - 1u)))
#define REG_FLTCON_BYTE(n) ((uint16_t)(0x1D0u + (n)))   /* one byte per filter */
#define REG_FLTOBJ(n)  ((uint16_t)(0x1F0u + 8u * (n)))
#define REG_MASK(n)    ((uint16_t)(0x1F4u + 8u * (n)))
#define REG_OSC      0xE00u
#define REG_IOCON    0xE04u
#define REG_ECCCON   0xE0Cu
#define REG_ECCSTAT  0xE10u
#define REG_DEVID    0xE14u

/* ECCCON (DS20006027B Register 3-4) */
#define ECCCON_ECCEN (1u << 0)
#define ECCCON_SECIE (1u << 1)
#define ECCCON_DEDIE (1u << 2)

#define RAM_START    0x400u
#define RAM_SIZE     2048u

/* CiCON */
#define CON_TXQEN    (1u << 20)
#define CON_STEF     (1u << 19)
#define CON_RTXAT    (1u << 16)
#define CON_BRSDIS   (1u << 12)
#define CON_ISOCRCEN (1u << 5)
#define CON_PXEDIS   (1u << 6)
#define MODE_NORMAL_FD 0u
#define MODE_LOOPBACK_INT 2u
#define MODE_CONFIG  4u

/* OSC (byte 1) */
#define OSC1_OSCRDY  (1u << 2)   /* bit 10 */

/* FIFOCON / TXQCON fields */
#define FC_PLSIZE(x) ((uint32_t)(x) << 29)  /* 0 = 8 bytes, 7 = 64 bytes */
#define FC_FSIZE(n)  ((uint32_t)((n) - 1u) << 24)
#define FC_TXAT(x)   ((uint32_t)(x) << 21)  /* 1 = three attempts */
#define FC_TXEN      (1u << 7)
#define FC_RXOVIE    (1u << 3)
#define FC_TFNRFNIE  (1u << 0)
#define FC1_UINC     0x01u   /* byte 1 bit 0 = bit 8 */
#define FC1_TXREQ    0x02u   /* byte 1 bit 1 = bit 9 */
/* FIFOSTA / TXQSTA byte 0 */
#define FS_TFNRFNIF  0x01u   /* TX: not full, RX: not empty */
#define FS_RXOVIF    0x08u

/* CiINT */
#define INT_TXIF     (1u << 0)
#define INT_RXIF     (1u << 1)
#define INT_TBCIF    (1u << 2)
#define INT_MODIF    (1u << 3)
#define INT_TEFIF    (1u << 4)
#define INT_ECCIF    (1u << 8)
#define INT_SPICRCIF (1u << 9)
#define INT_TXATIF   (1u << 10)
#define INT_RXOVIF   (1u << 11)
#define INT_SERRIF   (1u << 12)
#define INT_CERRIF   (1u << 13)
#define INT_WAKIF    (1u << 14)
#define INT_IVMIF    (1u << 15)
#define INT_IE(flag) ((flag) << 16)

/* CiTREC */
#define TREC_TXBO    (1u << 21)
#define TREC_TXBP    (1u << 20)
#define TREC_RXBP    (1u << 19)

/* Message object T1/R1 */
#define OBJ_IDE      (1u << 4)
#define OBJ_BRS      (1u << 6)
#define OBJ_FDF      (1u << 7)

/* FIFO plan */
#define FIFO_TX_FD   1u
#define FIFO_RX      2u
#define FIFO_RX_FD   3u
#define TXQ_DEPTH    8u
#define TX_FD_DEPTH  4u
#define RX_DEPTH     16u
#define RX_FD_DEPTH  4u

#define MODE_TIMEOUT_MS 50u
#define OSC_TIMEOUT_MS  20u

/* ---- low level ----------------------------------------------------------------------------- */
static app_status_t spi_cmd(uint8_t cmd, uint16_t addr, const uint8_t *tx, uint8_t *rx, size_t n)
{
    const uint8_t hdr[2] = { (uint8_t)((cmd << 4) | ((addr >> 8) & 0x0Fu)), (uint8_t)addr };
    port_spi_select(PORT_CS_CAN);
    app_status_t st = port_spi_xfer(hdr, NULL, 2);
    if (st == APP_OK && n > 0) {
        st = port_spi_xfer(tx, rx, n);
    }
    port_spi_deselect(PORT_CS_CAN);
    return st;
}

static app_status_t write_bytes(uint16_t addr, const uint8_t *d, size_t n)
{
    return spi_cmd(CMD_WRITE, addr, d, NULL, n);
}

static app_status_t read_bytes(uint16_t addr, uint8_t *d, size_t n)
{
    return spi_cmd(CMD_READ, addr, NULL, d, n);
}

static app_status_t write8(uint16_t addr, uint8_t v)
{
    return write_bytes(addr, &v, 1);
}

static app_status_t read8(uint16_t addr, uint8_t *v)
{
    return read_bytes(addr, v, 1);
}

app_status_t mcp_read32(uint16_t addr, uint32_t *v)
{
    uint8_t b[4];
    app_status_t st = read_bytes(addr, b, 4);
    *v = (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
    return st;
}

app_status_t mcp_write32(uint16_t addr, uint32_t v)
{
    const uint8_t b[4] = { (uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16), (uint8_t)(v >> 24) };
    return write_bytes(addr, b, 4);
}

static void put32le(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static uint32_t get32le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void delay_ms(uint32_t ms)
{
    uint32_t t0 = port_millis();
    while ((uint32_t)(port_millis() - t0) <= ms) {
    }
}

/* ---- DLC ---------------------------------------------------------------------------------- */
static const uint8_t k_dlc_len[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 20, 24, 32, 48, 64 };

uint8_t mcp_dlc_to_len(uint8_t dlc)
{
    return k_dlc_len[dlc & 0x0Fu];
}

uint8_t mcp_len_to_dlc(uint8_t len)
{
    for (uint8_t d = 0; d < 16; d++) {
        if (k_dlc_len[d] >= len) {
            return d;
        }
    }
    return 15;
}

/* ---- mode --------------------------------------------------------------------------------- */
static app_status_t request_mode(uint8_t mode)
{
    app_status_t st = write8((uint16_t)(REG_CON + 3u), mode); /* TXBWS = 0, ABAT = 0, REQOP = mode */
    if (st != APP_OK) {
        return st;
    }
    uint32_t t0 = port_millis();
    for (;;) {
        uint8_t b2;
        if ((st = read8((uint16_t)(REG_CON + 2u), &b2)) != APP_OK) {
            return st;
        }
        if ((b2 >> 5) == mode) {
            return APP_OK;
        }
        if ((uint32_t)(port_millis() - t0) > MODE_TIMEOUT_MS) {
            port_log("mcp: mode %u timeout (opmod %u)\r\n", mode, b2 >> 5);
            return APP_ERR_TIMEOUT;
        }
    }
}

/* ---- init --------------------------------------------------------------------------------- */
/* Write/read-back test on filter object 0 (filter must be disabled to be writable). */
static app_status_t check_spi(void)
{
    static const uint32_t patterns[2] = { 0xA5A55A5Au, 0x5A5AA5A5u };
    if (write8(REG_FLTCON_BYTE(0), 0) != APP_OK) {
        return APP_ERR;
    }
    for (unsigned i = 0; i < 2; i++) {
        uint32_t rd = 0;
        if (mcp_write32(REG_FLTOBJ(0), patterns[i]) != APP_OK || mcp_read32(REG_FLTOBJ(0), &rd) != APP_OK) {
            return APP_ERR;
        }
        /* bit 31 is unimplemented */
        if ((rd & 0x7FFFFFFFu) != (patterns[i] & 0x7FFFFFFFu)) {
            port_log("mcp: SPI check wrote %08lX read %08lX\r\n", (unsigned long)patterns[i], (unsigned long)rd);
            return APP_ERR_ID;
        }
    }
    return mcp_write32(REG_FLTOBJ(0), 0);
}

static app_status_t ram_init(void)
{
    uint8_t zeros[64];
    memset(zeros, 0, sizeof zeros);
    for (uint16_t a = RAM_START; a < RAM_START + RAM_SIZE; a += sizeof zeros) {
        app_status_t st = write_bytes(a, zeros, sizeof zeros);
        if (st != APP_OK) {
            return st;
        }
    }
    return APP_OK;
}

/* Standard-ID filter n -> fifo, matching (id & mask) == (sid & mask). */
static app_status_t set_filter_std(uint8_t n, uint16_t sid, uint16_t mask, uint8_t fifo)
{
    app_status_t st = write8(REG_FLTCON_BYTE(n), 0); /* disable before changing */
    if (st == APP_OK) {
        st = mcp_write32(REG_FLTOBJ(n), sid & 0x7FFu);                 /* EXIDE = 0 */
    }
    if (st == APP_OK) {
        st = mcp_write32(REG_MASK(n), (1u << 30) | (mask & 0x7FFu));   /* MIDE = 1: standard only */
    }
    if (st == APP_OK) {
        st = write8(REG_FLTCON_BYTE(n), (uint8_t)(0x80u | fifo));      /* FLTEN | FxBP */
    }
    return st;
}

static app_status_t init_common(uint8_t final_mode)
{
    app_status_t st;

    /* RESET is only allowed from Configuration mode (it is already there after power-up). */
    (void)request_mode(MODE_CONFIG);
    if ((st = spi_cmd(CMD_RESET, 0, NULL, NULL, 0)) != APP_OK) {
        return st;
    }
    delay_ms(2);

    /* Oscillator: 40 MHz crystal, no PLL, SYSCLK = 40 MHz (OSC defaults). */
    uint32_t t0 = port_millis();
    for (;;) {
        uint8_t osc1 = 0;
        if ((st = read8((uint16_t)(REG_OSC + 1u), &osc1)) != APP_OK) {
            return st;
        }
        if (osc1 & OSC1_OSCRDY) {
            break;
        }
        if ((uint32_t)(port_millis() - t0) > OSC_TIMEOUT_MS) {
            port_log("mcp: oscillator not ready (OSC[15:8] = %02X)\r\n", osc1);
            return APP_ERR_TIMEOUT;
        }
    }

    if ((st = check_spi()) != APP_OK) {
        return st;
    }
    uint8_t devid = 0;
    read8(REG_DEVID, &devid);
    port_log("mcp: DEVID id %u rev %u\r\n", devid >> 4, devid & 0x0Fu);

    /*
     * ECC on, then write the whole RAM once so reads never hit uninitialised ECC words.
     * SECIE/DEDIE are needed too: ECCIF combines the enabled ECCSTAT flags
     * (DS20005678E sections 10.3, 10.5.8 and Figure 10-1), so with ECCEN alone it never sets.
     */
    if ((st = mcp_write32(REG_ECCCON, ECCCON_ECCEN | ECCCON_SECIE | ECCCON_DEDIE)) != APP_OK ||
        (st = ram_init()) != APP_OK) {
        return st;
    }

    /* CiCON: TXQ on, no TEF, limited retransmissions, ISO CRC, keep REQOP = config. */
    uint32_t con;
    if ((st = mcp_read32(REG_CON, &con)) != APP_OK) {
        return st;
    }
    con &= ~(CON_STEF | CON_BRSDIS);
    con |= CON_TXQEN | CON_RTXAT | CON_ISOCRCEN | CON_PXEDIS;
    con = (con & ~(0x0Fu << 24) & ~(0xFu << 28)) | ((uint32_t)MODE_CONFIG << 24);
    if ((st = mcp_write32(REG_CON, con)) != APP_OK) {
        return st;
    }

    /*
     * Bit timing, SYSCLK 40 MHz, BRP = 0 -> TQ = 25 ns.
     * Nominal 500 kbps: 1 + 63 + 16 = 80 TQ, sample point 80 %, SJW 16.
     * Data 2 Mbps: 1 + 15 + 4 = 20 TQ, sample point 80 %, SJW 4. TDC auto, offset 15 TQ.
     */
    if ((st = mcp_write32(REG_NBTCFG, (0u << 24) | (62u << 16) | (15u << 8) | 15u)) != APP_OK ||
        (st = mcp_write32(REG_DBTCFG, (0u << 24) | (14u << 16) | (3u << 8) | 3u)) != APP_OK ||
        (st = mcp_write32(REG_TDC, (1u << 25) | (2u << 16) | (15u << 8))) != APP_OK) {
        return st;
    }

    /* TXQ and FIFOs (RAM is allocated in this order: TXQ, FIFO1, FIFO2, FIFO3). */
    if ((st = mcp_write32(REG_TXQCON, FC_PLSIZE(0) | FC_FSIZE(TXQ_DEPTH) | FC_TXAT(1))) != APP_OK ||
        (st = mcp_write32(REG_FIFOCON(FIFO_TX_FD),
                          FC_PLSIZE(7) | FC_FSIZE(TX_FD_DEPTH) | FC_TXAT(1) | FC_TXEN)) != APP_OK ||
        (st = mcp_write32(REG_FIFOCON(FIFO_RX),
                          FC_PLSIZE(0) | FC_FSIZE(RX_DEPTH) | FC_RXOVIE | FC_TFNRFNIE)) != APP_OK ||
        (st = mcp_write32(REG_FIFOCON(FIFO_RX_FD),
                          FC_PLSIZE(7) | FC_FSIZE(RX_FD_DEPTH) | FC_RXOVIE | FC_TFNRFNIE)) != APP_OK) {
        return st;
    }

    /* Filters: 0x120-0x13F (gauge events + heartbeats) -> FIFO2, FW_ACK -> FIFO3. ECU IDs added later. */
    if ((st = set_filter_std(0, CAN_ID_GAUGE_EVENT, 0x7E0u, FIFO_RX)) != APP_OK ||
        (st = set_filter_std(1, CAN_ID_FW_ACK, 0x7FFu, FIFO_RX_FD)) != APP_OK) {
        return st;
    }

    /*
     * IO: INT0/GPIO0 = XSTBY for the MCP2542FD STBY pin (low = normal); also latched low as a GPIO
     * output so the transceiver stays awake either way. INT1/GPIO1 is not connected: drive it low.
     * IOCON must be written one byte at a time.
     */
    if ((st = write8((uint16_t)(REG_IOCON + 1u), 0x00u)) != APP_OK ||   /* LAT1 = LAT0 = 0 */
        (st = write8((uint16_t)(REG_IOCON + 0u), 0x40u)) != APP_OK ||   /* XSTBYEN, TRIS1 = TRIS0 = out */
        (st = write8((uint16_t)(REG_IOCON + 3u), 0x03u)) != APP_OK) {   /* PM1 = PM0 = GPIO, nINT push-pull */
        return st;
    }

    /* Interrupts on nINT: RX not empty, RX overflow, bus error, system error, invalid message, ECC. */
    uint32_t ie = INT_IE(INT_RXIF) | INT_IE(INT_RXOVIF) | INT_IE(INT_CERRIF) | INT_IE(INT_SERRIF) |
                  INT_IE(INT_IVMIF) | INT_IE(INT_ECCIF);
    if ((st = mcp_write32(REG_INT, ie)) != APP_OK) {
        return st;
    }

    return request_mode(final_mode);
}

app_status_t mcp_init(void)
{
    return init_common(MODE_NORMAL_FD);
}

app_status_t mcp_init_loopback(void)
{
    return init_common(MODE_LOOPBACK_INT);
}

/* ---- transmit ----------------------------------------------------------------------------- */
static void build_header(uint8_t *obj, uint32_t id, bool ext, bool fdf, bool brs, uint8_t dlc)
{
    uint32_t t0 = ext ? (((id >> 18) & 0x7FFu) | ((id & 0x3FFFFu) << 11)) : (id & 0x7FFu);
    uint32_t t1 = (uint32_t)(dlc & 0x0Fu) | (ext ? OBJ_IDE : 0u) | (fdf ? OBJ_FDF : 0u) | (fdf && brs ? OBJ_BRS : 0u);
    put32le(obj, t0);
    put32le(obj + 4, t1);
}

static app_status_t queue(uint16_t sta, uint16_t ua_reg, uint16_t con, const uint8_t *obj, size_t obj_len)
{
    uint8_t s = 0;
    app_status_t st = read8(sta, &s);
    if (st != APP_OK) {
        return st;
    }
    if (!(s & FS_TFNRFNIF)) {
        return APP_ERR; /* full */
    }
    uint32_t ua;
    if ((st = mcp_read32(ua_reg, &ua)) != APP_OK) {
        return st;
    }
    if ((st = write_bytes((uint16_t)(RAM_START + (ua & 0x7FFu)), obj, obj_len)) != APP_OK) {
        return st;
    }
    return write8((uint16_t)(con + 1u), FC1_UINC | FC1_TXREQ);
}

app_status_t mcp_send(const can_msg_t *m)
{
    if (m == NULL || m->dlc > 8) {
        return APP_ERR_ARG;
    }
    uint8_t obj[16];
    memset(obj, 0, sizeof obj);
    build_header(obj, m->id, false, false, false, m->dlc);
    memcpy(obj + 8, m->data, m->dlc);
    return queue(REG_TXQSTA, REG_TXQUA, REG_TXQCON, obj, sizeof obj);
}

app_status_t mcp_send_fd(const mcp_frame_t *f)
{
    if (f == NULL || f->len > 64 || (!f->fdf && f->len > 8)) {
        return APP_ERR_ARG; /* classic frames carry at most 8 bytes */
    }
    uint8_t dlc = mcp_len_to_dlc(f->len);
    uint8_t padded = mcp_dlc_to_len(dlc);
    if (padded < 8) {
        padded = 8;
    }
    uint8_t obj[8 + 64];
    memset(obj, 0, sizeof obj);
    build_header(obj, f->id, f->ext, f->fdf, f->brs, dlc);
    memcpy(obj + 8, f->data, f->len);
    return queue(REG_FIFOSTA(FIFO_TX_FD), REG_FIFOUA(FIFO_TX_FD), REG_FIFOCON(FIFO_TX_FD), obj, 8u + padded);
}

/* ---- receive ------------------------------------------------------------------------------ */
static app_status_t pop(uint8_t fifo, uint8_t payload_max, mcp_frame_t *f)
{
    uint8_t s = 0;
    app_status_t st = read8(REG_FIFOSTA(fifo), &s);
    if (st != APP_OK) {
        return st;
    }
    if (!(s & FS_TFNRFNIF)) {
        return APP_ERR_EMPTY;
    }
    uint32_t ua;
    if ((st = mcp_read32(REG_FIFOUA(fifo), &ua)) != APP_OK) {
        return st;
    }
    uint8_t obj[8 + 64];
    if ((st = read_bytes((uint16_t)(RAM_START + (ua & 0x7FFu)), obj, 8u + payload_max)) != APP_OK) {
        return st;
    }
    if ((st = write8((uint16_t)(REG_FIFOCON(fifo) + 1u), FC1_UINC)) != APP_OK) {
        return st;
    }

    uint32_t r0 = get32le(obj);
    uint32_t r1 = get32le(obj + 4);
    f->ext = (r1 & OBJ_IDE) != 0;
    f->fdf = (r1 & OBJ_FDF) != 0;
    f->brs = (r1 & OBJ_BRS) != 0;
    f->id = f->ext ? (((r0 & 0x7FFu) << 18) | ((r0 >> 11) & 0x3FFFFu)) : (r0 & 0x7FFu);
    uint8_t len = mcp_dlc_to_len((uint8_t)(r1 & 0x0Fu));
    if (!f->fdf && len > 8) {
        len = 8; /* classic DLC 9-15 means 8 bytes */
    }
    if (len > payload_max) {
        len = payload_max;
    }
    f->len = len;
    memcpy(f->data, obj + 8, len);
    return APP_OK;
}

app_status_t mcp_receive(mcp_frame_t *f)
{
    if (f == NULL) {
        return APP_ERR_ARG;
    }
    app_status_t st = pop(FIFO_RX, 8, f);
    if (st != APP_ERR_EMPTY) {
        return st;
    }
    return pop(FIFO_RX_FD, 64, f);
}

/* ---- service ------------------------------------------------------------------------------ */
app_status_t mcp_service(mcp_status_t *s)
{
    uint32_t v;
    app_status_t st = mcp_read32(REG_INT, &v);
    if (st != APP_OK) {
        return st;
    }
    s->int_flags = v & 0xFFFFu;

    if (v & INT_RXOVIF) {
        uint32_t ov = 0;
        if (mcp_read32(REG_RXOVIF, &ov) == APP_OK) {
            for (uint8_t m = 1; m <= FIFO_RX_FD; m++) {
                if (ov & (1u << m)) {
                    write8(REG_FIFOSTA(m), 0x00u); /* clear RXOVIF (other byte-0 bits are read-only) */
                    s->rx_overflows++;
                }
            }
        }
    }
    if (v & INT_ECCIF) {
        write8(REG_ECCSTAT, 0x00u); /* SECIF/DEDIF are HS/C; clearing them clears ECCIF (read-only) */
        s->ecc_errors++;
    }
    if (v & INT_SERRIF) {
        s->sys_errors++; /* controller drops to restricted/listen-only: caller should re-run mcp_init() */
    }
    if (v & INT_CERRIF) {
        s->bus_errors++;
    }

    uint32_t trec;
    if (mcp_read32(REG_TREC, &trec) == APP_OK) {
        s->rec = (uint8_t)trec;
        s->tec = (uint8_t)(trec >> 8);
        s->bus_off = (trec & TREC_TXBO) != 0;
        s->error_passive = (trec & (TREC_TXBP | TREC_RXBP)) != 0;
    }

    /* Clear the writable flags that were set (writing 1 leaves a flag unchanged). */
    uint16_t clear = (uint16_t)(v & (INT_TBCIF | INT_MODIF | INT_SERRIF | INT_CERRIF | INT_WAKIF | INT_IVMIF));
    if (clear) {
        uint16_t w = (uint16_t)~clear;
        const uint8_t b[2] = { (uint8_t)w, (uint8_t)(w >> 8) };
        st = write_bytes(REG_INT, b, 2);
    }
    return st;
}
