/* fault_log.c - see fault_log.h */
#include "fault_log.h"

#include "../drivers/fram.h"
#include "../util/crc32.h"
#include "fram_map.h"

_Static_assert(sizeof(fault_entry_t) == FAULT_LOG_ENTRY_BYTES, "fault_entry_t layout");
_Static_assert(FAULT_LOG_ENTRIES * FAULT_LOG_ENTRY_BYTES <= FRAM_FAULTLOG_BYTES, "fault log too big");

static bool s_ok;
static bool s_any;          /* at least one valid entry exists */
static uint8_t s_newest;    /* slot of the newest entry */
static uint16_t s_seq;      /* seq of the newest entry */
static uint16_t s_boot;
static uint32_t s_logged;   /* fault bits already logged this power cycle */

static uint16_t slot_addr(unsigned slot)
{
    return (uint16_t)(FRAM_FAULTLOG + slot * FAULT_LOG_ENTRY_BYTES);
}

/** @brief Check byte over everything but the check field. */
static uint8_t entry_check(const fault_entry_t *e)
{
    fault_entry_t t = *e;
    t.check = 0;
    return (uint8_t)(crc32(&t, sizeof t) ^ 0x5Au); /* xor: an all-zero entry can't pass */
}

static bool read_slot(unsigned slot, fault_entry_t *e)
{
    return fram_read(slot_addr(slot), e, sizeof *e) == APP_OK && e->check == entry_check(e);
}

static void write_entry(reset_cause_t reset, uint32_t faults, uint32_t odo_km)
{
    uint8_t slot = s_any ? (uint8_t)((s_newest + 1u) % FAULT_LOG_ENTRIES) : 0u;
    fault_entry_t e = {
        .seq = (uint16_t)(s_any ? s_seq + 1u : 0u),
        .boot = s_boot,
        .faults = (uint16_t)faults,
        .reset = (uint8_t)reset,
        .odo_km = odo_km,
    };
    e.check = entry_check(&e);
    if (fram_write(slot_addr(slot), &e, sizeof e) != APP_OK) {
        return; /* best effort: try again with the next event */
    }
    s_any = true;
    s_newest = slot;
    s_seq = e.seq;
}

void fault_log_init(bool fram_ok, reset_cause_t reset, uint32_t faults, uint32_t odo_km)
{
    s_ok = fram_ok;
    s_any = false;
    s_logged = faults;
    s_boot = 1;
    if (!s_ok) {
        return;
    }
    fault_entry_t e;
    uint16_t last_boot = 0;
    for (unsigned i = 0; i < FAULT_LOG_ENTRIES; i++) {
        if (read_slot(i, &e) && (!s_any || (int16_t)(e.seq - s_seq) > 0)) {
            s_any = true;
            s_newest = (uint8_t)i;
            s_seq = e.seq;
            last_boot = e.boot;
        }
    }
    s_boot = (uint16_t)(last_boot + 1u);
    if (s_boot == 0u) {
        s_boot = 1u; /* wrapped */
    }
    write_entry(reset, faults, odo_km);
}

void fault_log_update(uint32_t faults, uint32_t odo_km)
{
    uint32_t fresh = faults & ~s_logged;
    if (!s_ok || fresh == 0u) {
        return;
    }
    s_logged |= fresh;
    write_entry(RESET_NONE, faults, odo_km);
}

uint16_t fault_log_boot_count(void)
{
    return s_boot;
}

bool fault_log_get(unsigned i, fault_entry_t *e)
{
    if (!s_ok || !s_any || i >= FAULT_LOG_ENTRIES || e == NULL) {
        return false;
    }
    unsigned slot = (s_newest + FAULT_LOG_ENTRIES - i) % FAULT_LOG_ENTRIES;
    /* Valid, and part of the current run (not a stale entry from before a gap). */
    return read_slot(slot, e) && e->seq == (uint16_t)(s_seq - i);
}
