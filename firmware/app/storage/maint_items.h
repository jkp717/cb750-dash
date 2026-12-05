/*
 * maint_items.h - maintenance items and their default intervals.
 *
 * To change an item or default: edit this table only. Intervals are in miles here and converted
 * to metres for storage. A rider can also change any interval at run time from the gauge
 * (SETTING_SET keys 10-13), which is saved in FRAM and overrides the default.
 *
 * Defaults are typical values for an air-cooled 1980s Honda four. Check them against the
 * CB750K service manual's maintenance schedule.
 */
#ifndef APP_MAINT_ITEMS_H
#define APP_MAINT_ITEMS_H

#include <stdint.h>

#define MAINT_ITEMS 4u
#define MILES_TO_M(mi) ((uint32_t)((mi) * 1609344ull / 1000ull))

typedef struct {
    const char *name;        /* short label for logs / the gauge */
    uint32_t default_miles;  /* 0 = disabled */
} maint_item_def_t;

#define MAINT_ITEM_TABLE                         \
    {                                            \
        { "Oil + filter", 3000u },               \
        { "Chain", 500u },                       \
        { "Valves", 6000u },                     \
        { "Spark plugs", 6000u },                \
    }

#endif /* APP_MAINT_ITEMS_H */
