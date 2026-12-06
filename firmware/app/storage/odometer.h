/*
 * odometer.h - odometer, trips A/B and maintenance reference points, kept in FRAM.
 *
 * Distances are integer metres. The sub-metre remainder lives in RAM only (< 1 m lost per key-off).
 * The record is written whenever it changes, at most every ODO_SAVE_PERIOD_MS, so with no
 * always-on supply at most ~0.1 s of travel is lost if power is cut while moving (key-off normally
 * happens stopped, with nothing unsaved). There is no brownout save. odo_flush() writes at once.
 */
#ifndef APP_ODOMETER_H
#define APP_ODOMETER_H

#include "../port.h"
#include "settings.h"

#define ODO_VERSION 2u  /* 2: added flags */
#define ODO_SAVE_PERIOD_MS 100u
#define ODO_TRIPS 2u

typedef struct {
    uint32_t odo_m;
    uint32_t trip_m[ODO_TRIPS];
    uint32_t maint_ref_m[MAINT_ITEMS]; /* odometer reading at the last service of each item */
    uint32_t flags;                    /* ODO_FLAG_* */
} odo_data_t;

#define ODO_FLAG_TOTAL_SET 0x01u  /* odometer has been set to the bike's mileage */

/*
 * Load from FRAM. pulse_count = current speed pulse count (pulse_meter_count) so counting
 * starts from here. If FRAM can't be read (SPI error), saving is disabled for this power cycle
 * so good data isn't overwritten; odo_ok() then returns false.
 */
app_status_t odo_init(uint32_t pulse_count);
bool odo_ok(void);

/* Add distance from the total speed pulse count. Call regularly (e.g. 10-50 Hz). */
void odo_update(uint32_t pulse_count, uint16_t circ_mm, uint8_t ppr);

/* Save if changed and ODO_SAVE_PERIOD_MS has passed. */
void odo_task(uint32_t now_ms);

/* Save now if changed. */
app_status_t odo_flush(void);

const odo_data_t *odo_get(void);

void odo_trip_reset(unsigned trip);
void odo_maint_reset(unsigned item);
/* Metres until the item is due (negative = overdue). interval_m = 0 means disabled -> INT32_MAX. */
int32_t odo_maint_remaining_m(unsigned item, uint32_t interval_m);
/* Set the odometer (to match the bike's existing mileage). The first time, all maintenance items
 * are reset to the new reading so they don't show as overdue. */
void odo_set_total_m(uint32_t odo_m);

#endif /* APP_ODOMETER_H */
