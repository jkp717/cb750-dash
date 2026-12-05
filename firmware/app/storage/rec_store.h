/*
 * rec_store.h - power-fail-safe record in FRAM: two copies with sequence number + CRC-32.
 *
 * Each save goes to the copy that does NOT hold the newest valid data, so a write cut short
 * by power loss can only damage the older copy. Load picks the valid copy with the higher
 * sequence number.
 *
 * On-FRAM layout per copy:
 *   u16 magic | u16 version | u32 seq | u16 len | u16 reserved | payload[len] | u32 crc
 * crc covers header + payload. Little-endian (native on Cortex-M; tests assume LE host).
 */
#ifndef APP_REC_STORE_H
#define APP_REC_STORE_H

#include "../port.h"

#define REC_HDR_BYTES   12u
#define REC_CRC_BYTES   4u
#define REC_MAX_PAYLOAD 236u  /* fits a 256-byte slot */

typedef struct {
    /* config */
    uint16_t addr_a;
    uint16_t addr_b;
    uint16_t slot_bytes;   /* space reserved per copy */
    uint16_t magic;
    uint16_t version;
    uint16_t payload_len;
    /* state */
    uint32_t seq;          /* sequence number of the newest valid copy */
    uint8_t newest;        /* 0 = A, 1 = B, 0xFF = none */
} rec_store_t;

/* Fill config, clear state. */
void rec_store_init(rec_store_t *rs, uint16_t addr_a, uint16_t addr_b, uint16_t slot_bytes,
                    uint16_t magic, uint16_t version, uint16_t payload_len);

/*
 * Load the newest valid copy into payload.
 * APP_ERR_EMPTY: neither copy valid (blank FRAM, or both corrupt, or version changed).
 * APP_ERR: SPI failure and no valid copy - do NOT write defaults over the record in this case.
 */
app_status_t rec_store_load(rec_store_t *rs, void *payload);

/* Save payload to the older copy. */
app_status_t rec_store_save(rec_store_t *rs, const void *payload);

#endif /* APP_REC_STORE_H */
