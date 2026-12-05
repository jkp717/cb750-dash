/* settings.c */
#include "settings.h"

#include "fram_map.h"
#include "rec_store.h"

#define SETTINGS_MAGIC 0x5354u /* "ST" */

_Static_assert(sizeof(settings_t) <= REC_MAX_PAYLOAD, "settings_t too large for its FRAM slot");

static rec_store_t s_store;
static bool s_store_ready;

static void store_setup(void)
{
    if (!s_store_ready) {
        rec_store_init(&s_store, FRAM_SETTINGS_A, FRAM_SETTINGS_B, FRAM_SETTINGS_SLOT,
                       SETTINGS_MAGIC, SETTINGS_VERSION, (uint16_t)sizeof(settings_t));
        s_store_ready = true;
    }
}

void settings_defaults(settings_t *s)
{
    *s = (settings_t){
        .tyre_circ_mm = 2040,     /* placeholder: measure the real rolling circumference */
        .speed_ppr = 1,
        .rpm_ppr = 1,
        .units = UNITS_MPH,
        .clock_24h = 0,
        .layout = 0,
        .oil_cold_dc = 600,       /* 60 degC */
        .oil_hot_dc = 1300,       /* 130 degC - placeholder, confirm for the air-cooled CB750 */
        .batt_low_mv = 12200,
        .batt_nocharge_mv = 13000,
        .batt_over_mv = 15000,
        .nocharge_rpm = 3000,
        .oil_warn_rpm = 500,
        .lockout_dkmh = 50,       /* 5 km/h */
    };
    static const maint_item_def_t k_items[MAINT_ITEMS] = MAINT_ITEM_TABLE;
    for (unsigned i = 0; i < MAINT_ITEMS; i++) {
        s->maint_interval_m[i] = MILES_TO_M(k_items[i].default_miles);
    }
}

bool settings_sanitize(settings_t *s)
{
    settings_t d;
    settings_defaults(&d);
    bool changed = false;

#define FIX(field, ok)            \
    do {                          \
        if (!(ok)) {              \
            s->field = d.field;   \
            changed = true;       \
        }                         \
    } while (0)

    FIX(tyre_circ_mm, s->tyre_circ_mm >= 1000 && s->tyre_circ_mm <= 3000);
    FIX(speed_ppr, s->speed_ppr >= 1 && s->speed_ppr <= 64);
    FIX(rpm_ppr, s->rpm_ppr >= 1 && s->rpm_ppr <= 4);
    FIX(units, s->units <= UNITS_KMH);
    FIX(clock_24h, s->clock_24h <= 1);
    FIX(layout, s->layout <= 15);
    FIX(oil_cold_dc, s->oil_cold_dc >= 0 && s->oil_cold_dc <= 1000);
    FIX(oil_hot_dc, s->oil_hot_dc >= 800 && s->oil_hot_dc <= 1600 && s->oil_hot_dc > s->oil_cold_dc);
    FIX(batt_low_mv, s->batt_low_mv >= 10000 && s->batt_low_mv <= 13500);
    FIX(batt_nocharge_mv, s->batt_nocharge_mv >= 11000 && s->batt_nocharge_mv <= 14000);
    FIX(batt_over_mv, s->batt_over_mv >= 14000 && s->batt_over_mv <= 17000);
    FIX(nocharge_rpm, s->nocharge_rpm >= 1000 && s->nocharge_rpm <= 8000);
    FIX(oil_warn_rpm, s->oil_warn_rpm >= 200 && s->oil_warn_rpm <= 3000);
    FIX(lockout_dkmh, s->lockout_dkmh <= 300);
    for (unsigned i = 0; i < MAINT_ITEMS; i++) {
        FIX(maint_interval_m[i], s->maint_interval_m[i] <= 100000000u); /* 100 000 km */
    }
    if (s->reserved0 != 0) {
        s->reserved0 = 0;
        changed = true;
    }
#undef FIX
    return changed;
}

app_status_t settings_load(settings_t *s)
{
    store_setup();
    app_status_t st = rec_store_load(&s_store, s);
    if (st == APP_OK) {
        if (settings_sanitize(s)) {
            port_log("settings: fixed out-of-range values\r\n");
            return rec_store_save(&s_store, s);
        }
        return APP_OK;
    }
    settings_defaults(s);
    if (st != APP_ERR_EMPTY) {
        port_log("settings: FRAM read failed (%d), using defaults without saving\r\n", (int)st);
        return st;
    }
    port_log("settings: none stored, writing defaults\r\n");
    return rec_store_save(&s_store, s);
}

app_status_t settings_save(settings_t *s)
{
    store_setup();
    settings_sanitize(s);
    return rec_store_save(&s_store, s);
}

uint32_t settings_seq(void)
{
    return s_store.seq;
}
