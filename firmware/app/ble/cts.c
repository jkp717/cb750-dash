/* cts.c */
#include "cts.h"

static bool leap(uint16_t y)
{
    return (y % 4u == 0 && y % 100u != 0) || y % 400u == 0;
}

static uint8_t days_in_month(uint16_t y, uint8_t m)
{
    static const uint8_t k[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    return (uint8_t)(k[m - 1u] + ((m == 2u && leap(y)) ? 1u : 0u));
}

bool cts_parse_current_time(const uint8_t *d, uint16_t len, cts_time_t *t)
{
    if (d == 0 || len < CTS_CURRENT_TIME_LEN) {
        return false;
    }
    cts_time_t v = {
        .year = (uint16_t)(d[0] | (d[1] << 8)),
        .month = d[2],
        .day = d[3],
        .hour = d[4],
        .minute = d[5],
        .second = d[6],
        .day_of_week = d[7],
        .fractions256 = d[8],
        .adjust_reason = d[9],
    };
    /* year 0 / month 0 / day 0 mean "unknown" in the spec: treat as invalid for a clock. */
    if (v.year < 2000u || v.year > 2199u || v.month < 1u || v.month > 12u || v.day < 1u ||
        v.day > days_in_month(v.year, v.month) || v.hour > 23u || v.minute > 59u || v.second > 59u ||
        v.day_of_week > 7u) {
        return false;
    }
    *t = v;
    return true;
}
