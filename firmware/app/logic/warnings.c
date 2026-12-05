/* warnings.c */
#include "warnings.h"

#include <string.h>

/* Hysteresis so bits don't chatter around a threshold. */
#define BATT_HYST_MV  200u
#define OILT_HYST_DC  20    /* 2 degC */

void warnings_init(warn_state_t *ws)
{
    memset(ws, 0, sizeof *ws);
}

static uint32_t sat_add(uint32_t a, uint32_t b)
{
    uint32_t r = a + b;
    return (r < a) ? UINT32_MAX : r;
}

/* Count up while cond holds, reset otherwise. Returns true once the count reaches limit. */
static bool timed(uint32_t *acc, bool cond, uint32_t dt_ms, uint32_t limit_ms)
{
    *acc = cond ? sat_add(*acc, dt_ms) : 0u;
    return *acc >= limit_ms;
}

uint32_t warnings_update(warn_state_t *ws, const warn_inputs_t *in, const settings_t *cfg, uint32_t dt_ms)
{
    uint32_t prev = ws->bits;
    uint32_t b = 0;

    /* Indicators: straight through. */
    if (in->neutral)       b |= WARN_NEUTRAL;
    if (in->hibeam)        b |= WARN_HIBEAM;
    if (in->turn_l_active) b |= WARN_TURN_L;
    if (in->turn_r_active) b |= WARN_TURN_R;

    /* Oil pressure: lamp when stopped, warning once running above oil_warn_rpm for 2 s. */
    bool running = in->rpm > cfg->oil_warn_rpm;
    if (in->oil_low) {
        if (timed(&ws->oil_low_running_ms, running, dt_ms, WARN_OIL_DELAY_MS)) {
            b |= WARN_OIL_PRESSURE;
        } else if (!running) {
            b |= WARN_OIL_LAMP;
        }
    } else {
        ws->oil_low_running_ms = 0;
    }

    /* Battery. */
    bool cranking = in->vin_mv < WARN_CRANKING_MV;
    if (cranking) {
        b |= WARN_CRANKING;
    }
    bool engine_settled_off = timed(&ws->engine_off_ms, in->rpm == 0, dt_ms, WARN_BATT_SETTLE_MS);

    uint32_t low_th = cfg->batt_low_mv + ((prev & WARN_BATT_LOW) ? BATT_HYST_MV : 0u);
    if (!cranking && engine_settled_off && in->vin_mv < low_th) {
        b |= WARN_BATT_LOW;
    }

    uint32_t nc_th = cfg->batt_nocharge_mv + ((prev & WARN_BATT_NOCHARGE) ? BATT_HYST_MV : 0u);
    bool nocharge_cond = !cranking && in->rpm > cfg->nocharge_rpm && in->vin_mv < nc_th;
    if (timed(&ws->nocharge_ms, nocharge_cond, dt_ms, WARN_BATT_DELAY_MS) ||
        ((prev & WARN_BATT_NOCHARGE) && nocharge_cond)) {
        b |= WARN_BATT_NOCHARGE;
    }

    uint32_t over_th = cfg->batt_over_mv - ((prev & WARN_BATT_OVER) ? BATT_HYST_MV : 0u);
    bool over_cond = in->vin_mv > over_th;
    if (timed(&ws->over_ms, over_cond, dt_ms, WARN_BATT_DELAY_MS) ||
        ((prev & WARN_BATT_OVER) && over_cond)) {
        b |= WARN_BATT_OVER;
    }

    /* Oil temperature. */
    if (in->oilt_status != OILT_OK) {
        b |= WARN_OILT_FAULT;
    } else {
        int32_t hot_th = cfg->oil_hot_dc - ((prev & WARN_OIL_HOT) ? OILT_HYST_DC : 0);
        int32_t cold_th = cfg->oil_cold_dc + ((prev & WARN_OIL_COLD) ? OILT_HYST_DC : 0);
        if (in->oil_temp_dc >= hot_th) {
            b |= WARN_OIL_HOT;
        } else if (in->oil_temp_dc < cold_th) {
            b |= WARN_OIL_COLD;
        }
    }

    ws->bits = b;
    return b;
}
