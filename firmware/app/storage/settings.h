/*
 * settings.h - user settings, stored in FRAM (two copies, CRC). Change SETTINGS_VERSION when the
 * struct layout changes (old records are then ignored and defaults are used).
 */
#ifndef APP_SETTINGS_H
#define APP_SETTINGS_H

#include "../port.h"
#include "maint_items.h"

#define SETTINGS_VERSION 1u

typedef enum { UNITS_MPH = 0, UNITS_KMH = 1 } units_t;

typedef struct {
    /* wheel / engine */
    uint16_t tyre_circ_mm;        /* rolling circumference of the sensed wheel */
    uint8_t speed_ppr;            /* speed pulses per wheel rev (magnets) */
    uint8_t rpm_ppr;              /* RPM pulses per crank rev (1 for one coil of the wasted-spark pair) */
    /* display */
    uint8_t units;                /* units_t */
    uint8_t clock_24h;            /* 0 = 12 h, 1 = 24 h */
    uint8_t layout;               /* gauge layout index */
    uint8_t reserved0;
    /* oil temperature, 0.1 degC */
    int16_t oil_cold_dc;
    int16_t oil_hot_dc;
    /* battery, mV */
    uint16_t batt_low_mv;         /* engine off, at key-on */
    uint16_t batt_nocharge_mv;    /* below this with RPM above nocharge_rpm */
    uint16_t batt_over_mv;
    uint16_t nocharge_rpm;
    /* oil pressure */
    uint16_t oil_warn_rpm;        /* oil-low becomes a warning above this RPM */
    /* riding lockout for settings/resets, 0.1 km/h */
    uint16_t lockout_dkmh;
    /* maintenance intervals in metres (0 = item disabled) */
    uint32_t maint_interval_m[MAINT_ITEMS];
} settings_t;

/* Defaults (see settings.c). */
void settings_defaults(settings_t *s);

/* Load from FRAM; falls back to defaults (and writes them) if nothing valid is stored. */
app_status_t settings_load(settings_t *s);

/* Validate ranges and save. Out-of-range fields are replaced with defaults first. */
app_status_t settings_save(settings_t *s);

/* Sequence number of the stored record (changes on every save). Sent in the CAN SETTINGS frame. */
uint32_t settings_seq(void);

/* Replace out-of-range fields with defaults. Returns true if anything changed. */
bool settings_sanitize(settings_t *s);

#endif /* APP_SETTINGS_H */
