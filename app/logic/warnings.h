/*
 * warnings.h - warning/indicator logic. Pure function of the inputs + time, called at a fixed
 * rate (e.g. 20 Hz) from the task loop. Output bits go into the CAN Status frame.
 */
#ifndef APP_WARNINGS_H
#define APP_WARNINGS_H

#include <stdbool.h>
#include <stdint.h>

#include "../inputs/analog.h"
#include "../storage/settings.h"

/* Indicator / warning bits (CAN Status frame). */
enum {
    WARN_NEUTRAL       = 1u << 0,  /* indicator */
    WARN_HIBEAM        = 1u << 1,  /* indicator */
    WARN_TURN_L        = 1u << 2,  /* indicator, held ~1 s (see turn.h) */
    WARN_TURN_R        = 1u << 3,
    WARN_OIL_LAMP      = 1u << 4,  /* oil-low switch closed with engine stopped: normal key-on lamp */
    WARN_OIL_PRESSURE  = 1u << 5,  /* oil-low with engine running: real warning */
    WARN_BATT_LOW      = 1u << 6,  /* engine off, below batt_low_mv */
    WARN_BATT_NOCHARGE = 1u << 7,  /* RPM above nocharge_rpm, below batt_nocharge_mv */
    WARN_BATT_OVER     = 1u << 8,  /* above batt_over_mv */
    WARN_OIL_COLD      = 1u << 9,
    WARN_OIL_HOT       = 1u << 10,
    WARN_OILT_FAULT    = 1u << 11, /* sensor open / short */
    WARN_CRANKING      = 1u << 12, /* VIN below ~10 V: voltage warnings suppressed */
};

typedef struct {
    uint32_t rpm;
    bool neutral;
    bool oil_low;          /* debounced OIL_LOW pin: true = pressure low */
    bool hibeam;
    bool turn_l_active;
    bool turn_r_active;
    uint32_t vin_mv;       /* filtered (~1 s) */
    int16_t oil_temp_dc;
    oilt_status_t oilt_status;
} warn_inputs_t;

typedef struct {
    uint32_t oil_low_running_ms;   /* time oil_low has been set while RPM > oil_warn_rpm */
    uint32_t nocharge_ms;
    uint32_t over_ms;
    uint32_t engine_off_ms;        /* time with RPM == 0 */
    uint32_t bits;                 /* last result */
} warn_state_t;

#define WARN_OIL_DELAY_MS      2000u
#define WARN_BATT_DELAY_MS     5000u
#define WARN_BATT_SETTLE_MS    2000u   /* engine off this long before checking batt_low */
#define WARN_CRANKING_MV       10000u

void warnings_init(warn_state_t *ws);

/* Advance by dt_ms and return the warning bits. */
uint32_t warnings_update(warn_state_t *ws, const warn_inputs_t *in, const settings_t *cfg, uint32_t dt_ms);

#endif /* APP_WARNINGS_H */
