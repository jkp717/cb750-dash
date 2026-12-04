/* test_main.c - host unit tests for app/. Build: see tests/Makefile. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../app/drivers/fram.h"
#include "../app/inputs/analog.h"
#include "../app/inputs/debounce.h"
#include "../app/inputs/pulse_meter.h"
#include "../app/inputs/turn.h"
#include "../app/logic/warnings.h"
#include "../app/storage/fram_map.h"
#include "../app/storage/odometer.h"
#include "../app/storage/rec_store.h"
#include "../app/storage/settings.h"
#include "../app/util/crc32.h"
#include "fake_port.h"

static int g_fail;
static int g_checks;

#define CHECK(cond)                                                          \
    do {                                                                     \
        g_checks++;                                                          \
        if (!(cond)) {                                                       \
            g_fail++;                                                        \
            printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);         \
        }                                                                    \
    } while (0)

#define CHECK_NEAR(a, b, tol)                                                \
    do {                                                                     \
        long _a = (long)(a), _b = (long)(b);                                 \
        g_checks++;                                                          \
        if (labs(_a - _b) > (long)(tol)) {                                   \
            g_fail++;                                                        \
            printf("  FAIL %s:%d: %s = %ld, expected %ld +/- %ld\n",         \
                   __FILE__, __LINE__, #a, _a, _b, (long)(tol));             \
        }                                                                    \
    } while (0)

static void test_crc32(void)
{
    puts("crc32");
    CHECK(crc32("123456789", 9) == 0xCBF43926u);
    uint32_t c = crc32_update(0, "12345", 5);
    c = crc32_update(c, "6789", 4);
    CHECK(c == 0xCBF43926u);
}

static void test_fram(void)
{
    puts("fram");
    fake_port_reset();
    CHECK(fram_init() == APP_OK);
    uint8_t w[5] = { 1, 2, 3, 4, 5 }, r[5] = { 0 };
    CHECK(fram_write(0x1234, w, 5) == APP_OK);
    CHECK(fram_read(0x1234, r, 5) == APP_OK);
    CHECK(memcmp(w, r, 5) == 0);
    CHECK(fram_write(0x7FFE, w, 5) == APP_ERR_ARG);
}

static void test_rec_store(void)
{
    puts("rec_store");
    fake_port_reset();
    rec_store_t rs;
    uint32_t v = 0, out = 0;
    rec_store_init(&rs, 0x100, 0x180, 0x80, 0xABCD, 1, sizeof v);
    CHECK(rec_store_load(&rs, &out) == APP_ERR_EMPTY);

    /* Saves alternate A, B, A ... and load returns the newest. */
    for (v = 1; v <= 5; v++) {
        CHECK(rec_store_save(&rs, &v) == APP_OK);
    }
    rec_store_init(&rs, 0x100, 0x180, 0x80, 0xABCD, 1, sizeof v);
    CHECK(rec_store_load(&rs, &out) == APP_OK);
    CHECK(out == 5);

    /* Power cut halfway through the next save: old value must survive. */
    v = 6;
    g_fram_write_limit = 8;
    rec_store_save(&rs, &v);
    g_fram_write_limit = -1;
    rec_store_init(&rs, 0x100, 0x180, 0x80, 0xABCD, 1, sizeof v);
    CHECK(rec_store_load(&rs, &out) == APP_OK);
    CHECK(out == 5);

    /* Next save after that still works and wins. */
    v = 7;
    CHECK(rec_store_save(&rs, &v) == APP_OK);
    rec_store_init(&rs, 0x100, 0x180, 0x80, 0xABCD, 1, sizeof v);
    CHECK(rec_store_load(&rs, &out) == APP_OK);
    CHECK(out == 7);

    /* Version change: ignored. */
    rec_store_init(&rs, 0x100, 0x180, 0x80, 0xABCD, 2, sizeof v);
    CHECK(rec_store_load(&rs, &out) == APP_ERR_EMPTY);

    /* SPI failure is reported as APP_ERR, not EMPTY. */
    rec_store_init(&rs, 0x100, 0x180, 0x80, 0xABCD, 1, sizeof v);
    g_fram_fail_reads = 100;
    CHECK(rec_store_load(&rs, &out) == APP_ERR);
    g_fram_fail_reads = 0;
}

static void test_settings(void)
{
    puts("settings");
    fake_port_reset();
    settings_t s;
    CHECK(settings_load(&s) == APP_OK); /* blank -> defaults written */
    CHECK(s.tyre_circ_mm == 2040);
    s.tyre_circ_mm = 1995;
    s.units = UNITS_KMH;
    CHECK(settings_save(&s) == APP_OK);
    settings_t t;
    CHECK(settings_load(&t) == APP_OK);
    CHECK(t.tyre_circ_mm == 1995 && t.units == UNITS_KMH);

    t.rpm_ppr = 0;
    t.oil_hot_dc = 100; /* below cold: invalid */
    CHECK(settings_sanitize(&t));
    CHECK(t.rpm_ppr == 1 && t.oil_hot_dc == 1300);
    CHECK(t.tyre_circ_mm == 1995); /* valid fields untouched */
}

static void test_odometer(void)
{
    puts("odometer");
    fake_port_reset();
    CHECK(odo_init(100) == APP_OK);
    CHECK(odo_get()->odo_m == 0);

    /* 2040 mm/pulse, 1 ppr: 1000 pulses = 2040 m. Feed in small steps like the task would. */
    uint32_t count = 100;
    for (int i = 0; i < 100; i++) {
        count += 10;
        odo_update(count, 2040, 1);
        g_fake_ms += 100;
        odo_task(g_fake_ms);
    }
    CHECK(odo_get()->odo_m == 2040);
    CHECK(odo_get()->trip_m[0] == 2040 && odo_get()->trip_m[1] == 2040);

    /* Reboot: value comes back from FRAM. */
    CHECK(odo_init(0) == APP_OK);
    CHECK(odo_get()->odo_m == 2040);

    /* 2 ppr, odd circumference: remainder carried, no drift. 3001 pulses * 2013 / 2 = 3020506.5 mm. */
    count = 0;
    for (int i = 0; i < 3001; i++) {
        odo_update(++count, 2013, 2);
    }
    CHECK(odo_get()->odo_m == 2040 + 3020);

    /* Glitch burst ignored. */
    uint32_t before = odo_get()->odo_m;
    odo_update(count + 100000, 2013, 2);
    CHECK(odo_get()->odo_m == before);

    /* Trips and maintenance. */
    odo_trip_reset(0);
    CHECK(odo_get()->trip_m[0] == 0);
    odo_maint_reset(1);
    CHECK(odo_maint_remaining_m(1, 5000) == 5000);
    CHECK(odo_maint_remaining_m(0, 0) == INT32_MAX);
    CHECK(odo_flush() == APP_OK);

    /* FRAM read failure: saving disabled, stored value not overwritten. */
    uint32_t stored = odo_get()->odo_m;
    g_fram_fail_reads = 100;
    CHECK(odo_init(0) == APP_ERR);
    g_fram_fail_reads = 0;
    CHECK(!odo_ok());
    odo_trip_reset(1); /* makes the record dirty */
    CHECK(odo_flush() == APP_ERR);
    CHECK(odo_init(0) == APP_OK);
    CHECK(odo_get()->odo_m == stored);
}

static void test_pulse_meter(void)
{
    puts("pulse_meter");
    pulse_meter_t pm;
    pulse_meter_init(&pm, 2000, 1000000); /* RPM: 2 ms blanking, 1 s timeout */
    CHECK(pulse_meter_period_us(&pm, 0) == 0);

    /* 3000 rpm = 20 ms period, plus ringing edges 300 us after each spark. */
    uint32_t t = 1000;
    for (int i = 0; i < 10; i++) {
        pulse_meter_edge(&pm, t);
        pulse_meter_edge(&pm, t + 300);
        t += 20000;
    }
    uint32_t p = pulse_meter_period_us(&pm, t - 20000 + 5000);
    CHECK(p == 20000);
    CHECK(rpm_from_period_us(p, 1) == 3000);
    CHECK(pulse_meter_count(&pm) == 10);

    /* No edges for 50 ms: period decays to elapsed time. */
    uint32_t last = t - 20000;
    CHECK(pulse_meter_period_us(&pm, last + 50000) == 50000);
    /* Timeout. */
    CHECK(pulse_meter_period_us(&pm, last + 1000001) == 0);

    /* Counter wrap. */
    pulse_meter_init(&pm, 2000, 1000000);
    pulse_meter_edge(&pm, 0xFFFFF000u);
    pulse_meter_edge(&pm, 0xFFFFF000u + 10000u);
    CHECK(pulse_meter_period_us(&pm, 0xFFFFF000u + 12000u) == 10000);

    /* Speed: 2040 mm, 1 ppr, 100 ms period = 20.4 m/s = 45.6 mph = 73.4 km/h. */
    uint32_t mm_s = speed_mm_s_from_period_us(100000, 2040, 1);
    CHECK(mm_s == 20400);
    CHECK_NEAR(speed_mm_s_to_dmph(mm_s), 456, 1);
    CHECK_NEAR(speed_mm_s_to_dkmh(mm_s), 734, 1);
}

static void test_analog(void)
{
    puts("analog");
    /* VDDA: cal taken at 3.6 V; same raw at 3.3 V reads 3.6/3.3 higher. */
    CHECK_NEAR(analog_vdda_mv(1655, 1517), 3300, 2);

    /* 14.4 V -> 2.597 V at the pin -> raw 3223 at VDDA 3300. */
    CHECK_NEAR(analog_vin_mv(3223, 3300), 14400, 10);

    oilt_status_t st;
    /* raw for R ohms with 1k pull-up: 4095 * R / (R + 1000). */
    struct { uint32_t ohms; int dc; } pts[] = { { 2676, 600 }, { 1331, 800 }, { 710, 1000 }, { 403, 1200 }, { 189, 1500 } };
    for (unsigned i = 0; i < sizeof pts / sizeof pts[0]; i++) {
        uint16_t raw = (uint16_t)((4095u * pts[i].ohms + (pts[i].ohms + 1000u) / 2u) / (pts[i].ohms + 1000u));
        int16_t dc = analog_oil_temp_dc(raw, &st);
        CHECK(st == OILT_OK);
        CHECK_NEAR(dc, pts[i].dc, 15); /* ADC quantisation */
    }
    analog_oil_temp_dc(4095, &st);
    CHECK(st == OILT_OPEN);
    analog_oil_temp_dc(5, &st);
    CHECK(st == OILT_SHORT);

    lpf_t f;
    lpf_init(&f, 3);
    CHECK(lpf_update(&f, 1000) == 1000);
    for (int i = 0; i < 200; i++) {
        lpf_update(&f, 2000);
    }
    CHECK_NEAR(lpf_update(&f, 2000), 2000, 8);
}

static void test_debounce_turn(void)
{
    puts("debounce/turn");
    debounce_t d;
    debounce_init(&d, 4, false);
    CHECK(!debounce_sample(&d, true));
    CHECK(!debounce_sample(&d, false)); /* bounce resets */
    for (int i = 0; i < 3; i++) {
        CHECK(!debounce_sample(&d, true));
    }
    CHECK(debounce_sample(&d, true));

    turn_t t;
    turn_init(&t, false, 0);
    CHECK(!turn_active(&t, 0));
    turn_edge(&t, true, 100);
    CHECK(turn_active(&t, 200));
    turn_edge(&t, false, 450);
    CHECK(turn_active(&t, 1400));   /* held between flashes */
    CHECK(!turn_active(&t, 1500));  /* 1 s after the lamp went out */
}

static void test_warnings(void)
{
    puts("warnings");
    settings_t cfg;
    settings_defaults(&cfg);
    warn_state_t ws;
    warnings_init(&ws);
    warn_inputs_t in = { .rpm = 0, .oil_low = true, .vin_mv = 12600, .oil_temp_dc = 250 };
    uint32_t b = warnings_update(&ws, &in, &cfg, 50);
    CHECK(b & WARN_OIL_LAMP);
    CHECK(!(b & WARN_OIL_PRESSURE));
    CHECK(b & WARN_OIL_COLD);

    /* Engine starts, oil still low: lamp off at once, warning after 2 s. */
    in.rpm = 1100;
    b = warnings_update(&ws, &in, &cfg, 50);
    CHECK(!(b & (WARN_OIL_LAMP | WARN_OIL_PRESSURE)));
    for (int i = 0; i < 40; i++) {
        b = warnings_update(&ws, &in, &cfg, 50);
    }
    CHECK(b & WARN_OIL_PRESSURE);
    in.oil_low = false;
    b = warnings_update(&ws, &in, &cfg, 50);
    CHECK(!(b & WARN_OIL_PRESSURE));

    /* Not charging at 4000 rpm, 12.8 V for 5 s. */
    in.rpm = 4000;
    in.vin_mv = 12800;
    for (int i = 0; i < 99; i++) {
        b = warnings_update(&ws, &in, &cfg, 50);
    }
    CHECK(!(b & WARN_BATT_NOCHARGE));
    b = warnings_update(&ws, &in, &cfg, 50);
    CHECK(b & WARN_BATT_NOCHARGE);
    /* Hysteresis: 13.1 V still on, 13.3 V off. */
    in.vin_mv = 13100;
    CHECK(warnings_update(&ws, &in, &cfg, 50) & WARN_BATT_NOCHARGE);
    in.vin_mv = 13300;
    CHECK(!(warnings_update(&ws, &in, &cfg, 50) & WARN_BATT_NOCHARGE));

    /* Cranking: low voltage suppressed. */
    warnings_init(&ws);
    in.rpm = 0;
    in.vin_mv = 8500;
    for (int i = 0; i < 100; i++) {
        b = warnings_update(&ws, &in, &cfg, 50);
    }
    CHECK(b & WARN_CRANKING);
    CHECK(!(b & WARN_BATT_LOW));
    /* Engine off, 11.9 V after settling: low. */
    in.vin_mv = 11900;
    b = warnings_update(&ws, &in, &cfg, 50);
    CHECK(b & WARN_BATT_LOW);

    /* Oil temp fault and hot. */
    in.oilt_status = OILT_OPEN;
    CHECK(warnings_update(&ws, &in, &cfg, 50) & WARN_OILT_FAULT);
    in.oilt_status = OILT_OK;
    in.oil_temp_dc = 1310;
    CHECK(warnings_update(&ws, &in, &cfg, 50) & WARN_OIL_HOT);
    in.oil_temp_dc = 1290; /* within hysteresis */
    CHECK(warnings_update(&ws, &in, &cfg, 50) & WARN_OIL_HOT);
    in.oil_temp_dc = 1270;
    CHECK(!(warnings_update(&ws, &in, &cfg, 50) & WARN_OIL_HOT));
}

int main(void)
{
    test_crc32();
    test_fram();
    test_rec_store();
    test_settings();
    test_odometer();
    test_pulse_meter();
    test_analog();
    test_debounce_turn();
    test_warnings();
    printf("\n%d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
