/* rec_store.c */
#include "rec_store.h"

#include <string.h>

#include "../drivers/fram.h"
#include "../util/crc32.h"

typedef struct {
    uint16_t magic;
    uint16_t version;
    uint32_t seq;
    uint16_t len;
    uint16_t reserved;
} rec_hdr_t;

_Static_assert(sizeof(rec_hdr_t) == REC_HDR_BYTES, "rec_hdr_t layout");

void rec_store_init(rec_store_t *rs, uint16_t addr_a, uint16_t addr_b, uint16_t slot_bytes,
                    uint16_t magic, uint16_t version, uint16_t payload_len)
{
    rs->addr_a = addr_a;
    rs->addr_b = addr_b;
    rs->slot_bytes = slot_bytes;
    rs->magic = magic;
    rs->version = version;
    rs->payload_len = payload_len;
    rs->seq = 0;
    rs->newest = 0xFF;
}

static bool config_ok(const rec_store_t *rs)
{
    return rs->payload_len <= REC_MAX_PAYLOAD &&
           (uint32_t)REC_HDR_BYTES + rs->payload_len + REC_CRC_BYTES <= rs->slot_bytes;
}

/* Read one copy into buf (header + payload + crc). Returns true if valid; *io_err set on SPI failure. */
static bool read_copy(const rec_store_t *rs, uint16_t addr, uint8_t *buf, uint32_t *seq_out, bool *io_err)
{
    size_t body = REC_HDR_BYTES + rs->payload_len;
    if (fram_read(addr, buf, body + REC_CRC_BYTES) != APP_OK) {
        *io_err = true;
        return false;
    }
    rec_hdr_t h;
    memcpy(&h, buf, sizeof h);
    if (h.magic != rs->magic || h.version != rs->version || h.len != rs->payload_len) {
        return false;
    }
    uint32_t stored;
    memcpy(&stored, buf + body, sizeof stored);
    if (crc32(buf, body) != stored) {
        return false;
    }
    *seq_out = h.seq;
    return true;
}

app_status_t rec_store_load(rec_store_t *rs, void *payload)
{
    if (!config_ok(rs) || payload == NULL) {
        return APP_ERR_ARG;
    }
    uint8_t buf[REC_HDR_BYTES + REC_MAX_PAYLOAD + REC_CRC_BYTES];
    uint32_t seq_a = 0, seq_b = 0;
    bool io_err = false;

    rs->newest = 0xFF;
    rs->seq = 0;
    if (read_copy(rs, rs->addr_a, buf, &seq_a, &io_err)) {
        memcpy(payload, buf + REC_HDR_BYTES, rs->payload_len);
        rs->newest = 0u;
        rs->seq = seq_a;
    }
    if (read_copy(rs, rs->addr_b, buf, &seq_b, &io_err) &&
        (rs->newest == 0xFF || (int32_t)(seq_b - seq_a) > 0)) { /* wrap-safe compare */
        memcpy(payload, buf + REC_HDR_BYTES, rs->payload_len);
        rs->newest = 1u;
        rs->seq = seq_b;
    }
    if (rs->newest != 0xFF) {
        return APP_OK;
    }
    return io_err ? APP_ERR : APP_ERR_EMPTY;
}

app_status_t rec_store_save(rec_store_t *rs, const void *payload)
{
    if (!config_ok(rs) || payload == NULL) {
        return APP_ERR_ARG;
    }
    uint8_t buf[REC_HDR_BYTES + REC_MAX_PAYLOAD + REC_CRC_BYTES];
    rec_hdr_t h = {
        .magic = rs->magic,
        .version = rs->version,
        .seq = rs->seq + 1u,
        .len = rs->payload_len,
        .reserved = 0,
    };
    size_t body = REC_HDR_BYTES + rs->payload_len;
    memcpy(buf, &h, sizeof h);
    memcpy(buf + REC_HDR_BYTES, payload, rs->payload_len);
    uint32_t crc = crc32(buf, body);
    memcpy(buf + body, &crc, sizeof crc);

    /* Overwrite the copy that is not the newest. If none is valid, start with A. */
    uint8_t target = (rs->newest == 0u) ? 1u : 0u;
    uint16_t addr = target ? rs->addr_b : rs->addr_a;
    app_status_t st = fram_write(addr, buf, body + REC_CRC_BYTES);
    if (st != APP_OK) {
        return st;
    }
    rs->seq = h.seq;
    rs->newest = target;
    return APP_OK;
}
