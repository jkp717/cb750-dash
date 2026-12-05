/*
 * cts.h - Current Time Service (0x1805) client parsing.
 *
 * Current Time characteristic (0x2A2B), 10 bytes, local time:
 *   year u16 LE | month 1-12 | day 1-31 | hours 0-23 | minutes 0-59 | seconds 0-59 |
 *   day of week 1-7 (Mon..Sun, 0 = unknown) | fractions256 | adjust reason
 * iOS exposes CTS to bonded peripherals; read it on every connection and subscribe for changes
 * (time zone / DST / manual adjustments).
 */
#ifndef APP_CTS_H
#define APP_CTS_H

#include <stdbool.h>
#include <stdint.h>

#define CTS_CURRENT_TIME_LEN 10u

/* Adjust reason bits */
#define CTS_ADJ_MANUAL      0x01u
#define CTS_ADJ_EXTERNAL    0x02u
#define CTS_ADJ_TIME_ZONE   0x04u
#define CTS_ADJ_DST         0x08u

typedef struct {
    uint16_t year;
    uint8_t month, day;
    uint8_t hour, minute, second;
    uint8_t day_of_week;   /* 1 = Monday .. 7 = Sunday, 0 = unknown */
    uint8_t fractions256;
    uint8_t adjust_reason;
} cts_time_t;

/* Parse and validate. Returns false on a short or out-of-range value (nothing written to *t). */
bool cts_parse_current_time(const uint8_t *data, uint16_t len, cts_time_t *t);

#endif /* APP_CTS_H */
