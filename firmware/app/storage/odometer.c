/* odometer.c */
#include "odometer.h"

#include <string.h>

#include "fram_map.h"
#include "rec_store.h"

#define ODO_MAGIC 0x4F44u /* "OD" */

/*
 * A jump larger than this is treated as a counter reset and dropped. Speed blanking caps real
 * input at ~3500 pulses/s (64 magnets at 400 km/h), so this covers a ~3.5 s task stall.
 * 0x2FFF compiles to a single compare (no extra flash vs. the old limit).
 */
#define ODO_MAX_PULSES_PER_UPDATE 0x2FFFu

_Static_assert(sizeof(odo_data_t) <= REC_MAX_PAYLOAD, "odo_data_t too large");

static rec_store_t s_store;
static odo_data_t s_data;
static bool s_ok;          /* storage usable */
static bool s_dirty;
static uint32_t s_last_count;
static uint32_t s_pulse_rem;  /* remainder of (pulses * circ) / ppr, in mm*ppr units */
static uint32_t s_mm_rem;     /* 0..999 */
static uint32_t s_last_save_ms;

app_status_t odo_init(uint32_t pulse_count)
{
    rec_store_init(&s_store, FRAM_ODO_A, FRAM_ODO_B, FRAM_ODO_SLOT, ODO_MAGIC, ODO_VERSION,
                   (uint16_t)sizeof(odo_data_t));
    s_last_count = pulse_count;
    s_pulse_rem = 0;
    s_mm_rem = 0;
    s_dirty = false;

    app_status_t st = rec_store_load(&s_store, &s_data);
    if (st == APP_OK) {
        s_ok = true;
        port_log("odo: %lu m\r\n", (unsigned long)s_data.odo_m);
        return APP_OK;
    }
    memset(&s_data, 0, sizeof s_data);
    if (st == APP_ERR_EMPTY) {
        s_ok = true;
        port_log("odo: no record, starting at 0\r\n");
        return rec_store_save(&s_store, &s_data);
    }
    s_ok = false;
    port_log("odo: FRAM read failed (%d), saving disabled\r\n", (int)st);
    return st;
}

bool odo_ok(void)
{
    return s_ok;
}

static void add_metres(uint32_t m)
{
    s_data.odo_m += m;
    for (unsigned i = 0; i < ODO_TRIPS; i++) {
        s_data.trip_m[i] += m;
    }
    s_dirty = true;
}

void odo_update(uint32_t pulse_count, uint16_t circ_mm, uint8_t ppr)
{
    uint32_t delta = pulse_count - s_last_count;
    s_last_count = pulse_count;
    if (delta == 0 || ppr == 0) {
        return;
    }
    if (delta > ODO_MAX_PULSES_PER_UPDATE) {
        port_log("odo: ignored %lu pulses\r\n", (unsigned long)delta);
        return;
    }
    uint32_t num = delta * circ_mm + s_pulse_rem;
    uint32_t mm = num / ppr;
    s_pulse_rem = num % ppr;
    s_mm_rem += mm;
    if (s_mm_rem >= 1000u) {
        add_metres(s_mm_rem / 1000u);
        s_mm_rem %= 1000u;
    }
}

static app_status_t save(void)
{
    if (!s_ok) {
        return APP_ERR;
    }
    app_status_t st = rec_store_save(&s_store, &s_data);
    if (st == APP_OK) {
        s_dirty = false;
    }
    return st;
}

void odo_task(uint32_t now_ms)
{
    if (s_dirty && (uint32_t)(now_ms - s_last_save_ms) >= ODO_SAVE_PERIOD_MS) {
        s_last_save_ms = now_ms;
        (void)save();
    }
}

app_status_t odo_flush(void)
{
    return s_dirty ? save() : APP_OK;
}

const odo_data_t *odo_get(void)
{
    return &s_data;
}

void odo_trip_reset(unsigned trip)
{
    if (trip < ODO_TRIPS) {
        s_data.trip_m[trip] = 0;
        s_dirty = true;
    }
}

void odo_maint_reset(unsigned item)
{
    if (item < MAINT_ITEMS) {
        s_data.maint_ref_m[item] = s_data.odo_m;
        s_dirty = true;
    }
}

int32_t odo_maint_remaining_m(unsigned item, uint32_t interval_m)
{
    if (item >= MAINT_ITEMS || interval_m == 0) {
        return INT32_MAX;
    }
    int64_t since = (int64_t)s_data.odo_m - s_data.maint_ref_m[item];
    int64_t rem = (int64_t)interval_m - since;
    if (rem > INT32_MAX) {
        rem = INT32_MAX;
    } else if (rem < INT32_MIN) {
        rem = INT32_MIN;
    }
    return (int32_t)rem;
}

void odo_set_total_m(uint32_t odo_m)
{
    s_data.odo_m = odo_m;
    if (!(s_data.flags & ODO_FLAG_TOTAL_SET)) {
        for (unsigned i = 0; i < MAINT_ITEMS; i++) {
            s_data.maint_ref_m[i] = odo_m;
        }
        s_data.flags |= ODO_FLAG_TOTAL_SET;
    }
    s_dirty = true;
}
