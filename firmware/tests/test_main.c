/* test_main.c - host unit tests for app/. Build: see tests/Makefile. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../app/ble/ancs.h"
#include "../app/ble/cts.h"
#include "../app/ble/phone.h"
#include "../app/can/can_msgs.h"
#include "../app/drivers/fram.h"
#include "../app/drivers/mcp2518fd.h"
#include "../app/inputs/analog.h"
#include "../app/inputs/debounce.h"
#include "../app/inputs/pulse_meter.h"
#include "../app/inputs/turn.h"
#include "../app/logic/warnings.h"
#include "../app/storage/fault_log.h"
#include "../app/storage/fram_map.h"
#include "../app/storage/odometer.h"
#include "../app/storage/rec_store.h"
#include "../app/storage/settings.h"
#include "../app/util/crc32.h"
#include "../app/drivers/spiflash.h"
#include "../bringup/bringup.h"
#include "fake_ble.h"
#include "fake_bringup_hw.h"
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

    /* ~1 s task stall at speed: 3500 pulses in one update are kept. 3500 * 2013 / 2 = 3522.75 m. */
    uint32_t pre = odo_get()->odo_m;
    count += 3500;
    odo_update(count, 2013, 2);
    CHECK(odo_get()->odo_m == pre + 3522 || odo_get()->odo_m == pre + 3523);
    odo_update(count, 2013, 2);

    /* Glitch burst (counter reset) ignored. */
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

    /* First odometer set resets maintenance; later sets don't. */
    odo_set_total_m(40000000u);
    CHECK(odo_maint_remaining_m(0, 5000) == 5000 && odo_maint_remaining_m(2, 5000) == 5000);
    CHECK(odo_get()->flags & ODO_FLAG_TOTAL_SET);
    CHECK(odo_flush() == APP_OK);
    CHECK(odo_init(0) == APP_OK);
    odo_set_total_m(40001000u);
    CHECK(odo_maint_remaining_m(0, 5000) == 4000);
}

static void test_fault_log(void)
{
    puts("fault_log");
    fake_port_reset();
    fault_entry_t e;

    /* Blank FRAM (all 0x00 and all 0xFF): no valid entries, first boot is 1. */
    memset(&g_fram[FRAM_FAULTLOG], 0xFF, FRAM_FAULTLOG_BYTES);
    fault_log_init(true, RESET_POWER, 0, 100);
    CHECK(fault_log_boot_count() == 1);
    CHECK(fault_log_get(0, &e) && e.reset == RESET_POWER && e.boot == 1 && e.odo_km == 100);
    CHECK(!fault_log_get(1, &e));
    memset(&g_fram[FRAM_FAULTLOG], 0x00, FRAM_FAULTLOG_BYTES);
    fault_log_init(true, RESET_POWER, 0, 100);
    CHECK(fault_log_boot_count() == 1);

    /* A fault bit logs once per power cycle; a second new bit logs again with both set. */
    fault_log_update(0x10, 101);
    CHECK(fault_log_get(0, &e) && e.reset == RESET_NONE && e.faults == 0x10 && e.odo_km == 101);
    fault_log_update(0x10, 102);
    fault_log_update(0, 102);
    fault_log_update(0x10, 103);   /* clears and sets again: not logged twice */
    CHECK(fault_log_get(0, &e) && e.odo_km == 101);
    fault_log_update(0x12, 104);
    CHECK(fault_log_get(0, &e) && e.faults == 0x12);
    CHECK(fault_log_get(1, &e) && e.faults == 0x10);

    /* 20 more boots: ring wraps, boot count and order kept. */
    for (unsigned i = 0; i < 20; i++) {
        fault_log_init(true, RESET_PIN, 0, 200 + i);
    }
    CHECK(fault_log_boot_count() == 21);
    CHECK(fault_log_get(0, &e) && e.boot == 21 && e.odo_km == 219);
    CHECK(fault_log_get(15, &e) && e.boot == 6);
    CHECK(!fault_log_get(16, &e));

    /* Torn write: the newest entry is damaged, the previous one becomes newest. */
    uint16_t newest_slot = 0;
    for (uint16_t s = 0; s < FAULT_LOG_ENTRIES; s++) {
        memcpy(&e, &g_fram[FRAM_FAULTLOG + s * FAULT_LOG_ENTRY_BYTES], sizeof e);
        if (e.boot == 21) {
            newest_slot = s;
        }
    }
    g_fram[FRAM_FAULTLOG + newest_slot * FAULT_LOG_ENTRY_BYTES + 5] ^= 0xFFu;
    fault_log_init(true, RESET_IWDG, 0x01, 300);
    CHECK(fault_log_boot_count() == 21);   /* boot 20 was the newest valid entry */
    CHECK(fault_log_get(0, &e) && e.reset == RESET_IWDG && e.faults == 0x01);
    CHECK(fault_log_get(1, &e) && e.boot == 20);

    /* FRAM fault: disabled, nothing written. */
    uint8_t before[FRAM_FAULTLOG_BYTES];
    memcpy(before, &g_fram[FRAM_FAULTLOG], sizeof before);
    fault_log_init(false, RESET_POWER, 0x01, 400);
    fault_log_update(0x03, 400);
    CHECK(memcmp(before, &g_fram[FRAM_FAULTLOG], sizeof before) == 0);
    CHECK(!fault_log_get(0, &e));
}

static void test_pulse_meter(void)
{
    puts("pulse_meter");
    pulse_meter_t pm;
    static volatile uint32_t buf[PULSE_METER_MAX_AVG];
    pulse_meter_init(&pm, buf, (uint8_t)PULSE_METER_MAX_AVG, 2000, 1000000, PULSE_METER_RPM_AVG); /* RPM: 2 ms blanking, 1 s timeout */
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

    /* Single edge then a long gap: cleared at timeout, so a counter wrap can't make a fake period. */
    pulse_meter_init(&pm, buf, (uint8_t)PULSE_METER_MAX_AVG, 2000, 1000000, PULSE_METER_RPM_AVG);
    pulse_meter_edge(&pm, 1000);
    CHECK(pulse_meter_period_us(&pm, 500000) == 0);
    CHECK(pulse_meter_period_us(&pm, 2000000) == 0);
    CHECK(!pm.have_edge);
    pulse_meter_edge(&pm, 1000u + 50000u); /* same low 32 bits as ~71 min later */
    CHECK(pulse_meter_period_us(&pm, 1000u + 60000u) == 0);

    /* Small buffer: n_avg is clamped to its size, so a larger request can't overrun it. */
    static volatile uint32_t small[PULSE_METER_RPM_AVG + 1u];
    small[PULSE_METER_RPM_AVG] = 0xA5A5A5A5u; /* guard word past the 4 used entries */
    pulse_meter_init(&pm, small, (uint8_t)PULSE_METER_RPM_AVG, 2000, 1000000, 8);
    CHECK(pm.n_avg == PULSE_METER_RPM_AVG);
    pulse_meter_configure(&pm, 2000, 1000000, 64);
    CHECK(pm.n_avg == PULSE_METER_RPM_AVG);
    for (uint32_t k = 0, tt = 1000; k < 20; k++, tt += 10000u) {
        pulse_meter_edge(&pm, tt);
    }
    CHECK(small[PULSE_METER_RPM_AVG] == 0xA5A5A5A5u);
    CHECK(pulse_meter_period_us(&pm, 1000u + 19u * 10000u + 100u) == 10000);

    /* Counter wrap. */
    pulse_meter_init(&pm, buf, (uint8_t)PULSE_METER_MAX_AVG, 2000, 1000000, PULSE_METER_RPM_AVG);
    pulse_meter_edge(&pm, 0xFFFFF000u);
    pulse_meter_edge(&pm, 0xFFFFF000u + 10000u);
    CHECK(pulse_meter_period_us(&pm, 0xFFFFF000u + 12000u) == 10000);

    /* Speed: 2040 mm, 1 ppr, 100 ms period = 20.4 m/s = 45.6 mph = 73.4 km/h. */
    uint32_t mm_s = speed_mm_s_from_period_us(100000, 2040, 1);
    CHECK(mm_s == 20400);
    CHECK_NEAR(speed_mm_s_to_dmph(mm_s), 456, 1);
    CHECK_NEAR(speed_mm_s_to_dkmh(mm_s), 734, 1);

    /* Speed config from tyre + magnets: blanking at 400 km/h, timeout at 3 mph, average = magnets. */
    speed_meter_cfg_t c1 = speed_meter_cfg(2040, 1);
    CHECK_NEAR(c1.min_period_us, 18360, 1);
    CHECK_NEAR(c1.timeout_us, 1521252, 1);
    CHECK(c1.n_avg == 1);
    speed_meter_cfg_t c8 = speed_meter_cfg(2040, 8);
    CHECK_NEAR(c8.min_period_us, 2295, 1);
    CHECK_NEAR(c8.timeout_us, 190156, 1);
    CHECK(c8.n_avg == 8);
    CHECK(speed_meter_cfg(2040, 0).n_avg == 1);
    CHECK(speed_meter_cfg(2040, 200).n_avg == PULSE_METER_MAX_AVG);

    /* 8 unevenly spaced magnets at a steady speed: the per-pulse periods differ by up to 4 %, but the
     * one-turn average is exact at every pulse. 100 ms per turn = 12.5 ms average spacing. */
    static const uint32_t gaps[8] = { 12000, 13000, 12200, 12800, 12500, 12400, 12600, 12500 };
    pulse_meter_init(&pm, buf, (uint8_t)PULSE_METER_MAX_AVG, c8.min_period_us, c8.timeout_us, c8.n_avg);
    t = 5000;
    pulse_meter_edge(&pm, t);
    for (int i = 0; i < 40; i++) {
        t += gaps[i % 8];
        pulse_meter_edge(&pm, t);
        if (i >= 7) {
            CHECK(pulse_meter_period_us(&pm, t + 100) == 12500);
        }
    }
    CHECK(speed_mm_s_from_period_us(12500, 2040, 8) == 20400);
    /* Partway through the first turn the average uses what it has. */
    pulse_meter_init(&pm, buf, (uint8_t)PULSE_METER_MAX_AVG, c8.min_period_us, c8.timeout_us, c8.n_avg);
    pulse_meter_edge(&pm, 1000);
    pulse_meter_edge(&pm, 13000);
    pulse_meter_edge(&pm, 26000);
    CHECK(pulse_meter_period_us(&pm, 26100) == 12500);

    /* Reconfiguring (magnet count changed) keeps the edge count for the odometer, restarts the average. */
    uint32_t n_before = pulse_meter_count(&pm);
    pulse_meter_configure(&pm, c1.min_period_us, c1.timeout_us, c1.n_avg);
    CHECK(pulse_meter_count(&pm) == n_before);
    CHECK(pulse_meter_period_us(&pm, 26100) == 0);
    pulse_meter_edge(&pm, 126000);
    CHECK(pulse_meter_period_us(&pm, 126100) == 100000);
    CHECK(pulse_meter_count(&pm) == n_before + 1u);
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

static void test_can_msgs(void)
{
    puts("can_msgs");
    can_msg_t m;
    uint8_t ctr = 0;

    can_status_t st = { .warn_bits = 0x1234, .turn_raw = CAN_TURN_L_LIT, .sys_flags = CAN_SYS_CLOCK_SYNCED };
    can_pack_status(&m, &st, 0x1B); /* only low nibble used */
    CHECK(m.id == 0x100 && m.dlc == 8);
    CHECK(m.data[0] == 0x34 && m.data[1] == 0x12); /* little-endian */
    CHECK(m.data[7] == 0xB0);
    can_status_t st2;
    CHECK(can_unpack_status(&m, &st2, &ctr));
    CHECK(st2.warn_bits == 0x1234 && st2.turn_raw == CAN_TURN_L_LIT && ctr == 0x0B);
    CHECK(!can_unpack_speed_rpm(&m, &(can_speed_rpm_t){ 0 }, NULL)); /* wrong id */

    can_engine_clock_t ec = { .oil_temp_dc = -125, .oilt_status = 0, .hour = CAN_HOUR_NOT_SYNCED };
    can_pack_engine_clock(&m, &ec, 1);
    can_engine_clock_t ec2;
    CHECK(can_unpack_engine_clock(&m, &ec2, NULL));
    CHECK(ec2.oil_temp_dc == -125 && ec2.hour == CAN_HOUR_NOT_SYNCED);

    can_trip_t tr = { .trip_a_m = 123456, .trip_b_m = 4000000000u };
    can_pack_trip(&m, &tr, 2);
    can_trip_t tr2;
    CHECK(can_unpack_trip(&m, &tr2, NULL));
    CHECK(tr2.trip_a_m == 123460);              /* 10 m resolution */
    CHECK(tr2.trip_b_m == 0xFFFFFFu * 10u);     /* saturates */

    can_maint_t mt = { .item = 2, .state = CAN_MAINT_OVERDUE, .remaining_m = -1500 };
    can_pack_maint(&m, &mt, 3);
    can_maint_t mt2;
    CHECK(can_unpack_maint(&m, &mt2, NULL) && mt2.remaining_m == -1500 && mt2.item == 2);

    can_setting_set_t ss = { .key = CAN_SET_TYRE_CIRC_MM, .value = 1995 };
    can_pack_setting_set(&m, &ss, 4);
    can_setting_set_t ss2;
    CHECK(can_unpack_setting_set(&m, &ss2, NULL) && ss2.key == CAN_SET_TYRE_CIRC_MM && ss2.value == 1995);
    ss.key = CAN_SET_SPEED_MAGNETS;
    ss.value = 8;
    can_pack_setting_set(&m, &ss, 5);
    CHECK(m.data[0] == 8);
    CHECK(can_unpack_setting_set(&m, &ss2, NULL) && ss2.key == CAN_SET_SPEED_MAGNETS && ss2.value == 8);

    can_hb_t hb = { .ver = { 0, 1, 2 }, .state = CAN_HB_RUN, .fault_bits = 0x8001, .extra = 77 };
    can_pack_hb(&m, CAN_ID_GAUGE_HB, &hb, 5);
    can_hb_t hb2;
    CHECK(!can_unpack_hb(&m, CAN_ID_BRAIN_HB, &hb2, NULL));
    CHECK(can_unpack_hb(&m, CAN_ID_GAUGE_HB, &hb2, NULL) && hb2.fault_bits == 0x8001 && hb2.extra == 77);

    /* Phone alert round trip, several lengths. */
    static const char *texts[] = { "", "Bob", "Josh P", "Mom (mobile) - running late, be there in 10" };
    for (unsigned t = 0; t < sizeof texts / sizeof texts[0]; t++) {
        can_alert_tx_t tx;
        can_alert_rx_t rx;
        can_alert_rx_init(&rx);
        can_alert_tx_init(&tx, (uint8_t)t, CAN_ALERT_TEXT, texts[t], strlen(texts[t]));
        bool done = false;
        int frames = 0;
        while (can_alert_tx_next(&tx, &m)) {
            frames++;
            done = can_alert_rx_feed(&rx, &m, 0);
        }
        CHECK(done);
        CHECK(frames == tx.n_frames);
        CHECK(rx.type == CAN_ALERT_TEXT && strcmp(rx.text, texts[t]) == 0);
    }

    /* Long UTF-8 text is cut to <= 88 bytes without splitting a character. */
    char longtxt[114];
    memset(longtxt, 'a', sizeof longtxt);
    longtxt[87] = (char)0xC3; /* 'é' = C3 A9 straddles the 88-byte limit */
    longtxt[88] = (char)0xA9;
    can_alert_tx_t tx;
    can_alert_tx_init(&tx, 1, CAN_ALERT_TEXT, longtxt, 114);
    CHECK(tx.len == 87);
    CHECK(tx.n_frames == 13);

    /* Missing frame -> never completes; times out, next alert still works. */
    can_alert_rx_t rx;
    can_alert_rx_init(&rx);
    can_alert_tx_init(&tx, 3, CAN_ALERT_TEXT, texts[3], strlen(texts[3]));
    can_alert_tx_next(&tx, &m);
    CHECK(!can_alert_rx_feed(&rx, &m, 0));
    can_alert_tx_next(&tx, &m); /* drop frame 1 */
    bool done = false;
    while (can_alert_tx_next(&tx, &m)) {
        done |= can_alert_rx_feed(&rx, &m, 10);
    }
    CHECK(!done);
    can_alert_tx_init(&tx, 4, CAN_ALERT_INCOMING_CALL, "Bob", 3);
    can_alert_tx_next(&tx, &m);
    CHECK(can_alert_rx_feed(&rx, &m, 500));
    CHECK(rx.type == CAN_ALERT_INCOMING_CALL && strcmp(rx.text, "Bob") == 0);
}

static uint32_t mem32(uint16_t a)
{
    return (uint32_t)g_mcp[a] | ((uint32_t)g_mcp[a + 1] << 8) | ((uint32_t)g_mcp[a + 2] << 16) |
           ((uint32_t)g_mcp[a + 3] << 24);
}

static void set32(uint16_t a, uint32_t v)
{
    g_mcp[a] = (uint8_t)v;
    g_mcp[a + 1] = (uint8_t)(v >> 8);
    g_mcp[a + 2] = (uint8_t)(v >> 16);
    g_mcp[a + 3] = (uint8_t)(v >> 24);
}

static void test_spiflash_busy(void)
{
    puts("spiflash busy");
    fake_port_reset();
    fake_flash_reset();
    uint8_t d[4] = { 1, 2, 3, 4 };
    g_flash_busy = true;
    CHECK(spiflash_page_program_start(0, d, 4) == APP_ERR_BUSY);
    CHECK(spiflash_sector_erase_start(0) == APP_ERR_BUSY);
    CHECK(g_flash[0] == 0xFF);
    g_flash_busy = false;
    CHECK(spiflash_page_program_start(0, d, 4) == APP_OK);
    CHECK(g_flash[0] == 1 && g_flash[3] == 4);

    /* Retry: busy until the deadline, then timeout; cleared state restarts the clock. */
    spiflash_retry_t r = { 0 };
    g_flash_busy = true;
    CHECK(spiflash_retry(&r, spiflash_sector_erase_start(0), 1000, 500) == APP_ERR_BUSY);
    CHECK(spiflash_retry(&r, spiflash_sector_erase_start(0), 1500, 500) == APP_ERR_BUSY);
    CHECK(spiflash_retry(&r, spiflash_sector_erase_start(0), 1501, 500) == APP_ERR_TIMEOUT);
    CHECK(!r.waiting);
    CHECK(g_flash[0] == 1); /* nothing erased while busy */
    CHECK(spiflash_retry(&r, spiflash_sector_erase_start(0), 2000, 500) == APP_ERR_BUSY);
    g_flash_busy = false;
    CHECK(spiflash_retry(&r, spiflash_sector_erase_start(0), 2100, 500) == APP_OK);
    CHECK(!r.waiting && g_flash[0] == 0xFF);
    CHECK(spiflash_retry(&r, APP_ERR_ARG, 2200, 500) == APP_ERR_ARG);

    /* SPI failure on the status read: reported as the SPI error, not as busy, and passed straight
     * through by the retry helper. spiflash_busy() still treats it as busy. */
    g_flash[0] = 0xFF;
    g_flash_fail_xfers = 1;
    CHECK(spiflash_page_program_start(0, d, 4) == APP_ERR);
    CHECK(g_flash[0] == 0xFF);
    g_flash_fail_xfers = 1;
    CHECK(spiflash_retry(&r, spiflash_sector_erase_start(0), 3000, 500) == APP_ERR && !r.waiting);
    g_flash_fail_xfers = 1;
    CHECK(spiflash_busy());
    CHECK(!spiflash_busy());
}

static void test_mcp2518fd(void)
{
    puts("mcp2518fd");
    CHECK(mcp_len_to_dlc(0) == 0 && mcp_len_to_dlc(8) == 8 && mcp_len_to_dlc(9) == 9);
    CHECK(mcp_len_to_dlc(20) == 11 && mcp_len_to_dlc(64) == 15 && mcp_len_to_dlc(33) == 14);
    CHECK(mcp_dlc_to_len(13) == 32 && mcp_dlc_to_len(15) == 64);
    mcp_frame_t bad = { .id = 0x141, .fdf = false, .len = 12 };
    CHECK(mcp_send_fd(&bad) == APP_ERR_ARG); /* classic frame > 8 bytes */

    fake_port_reset();
    fake_mcp_reset();
    CHECK(mcp_init() == APP_OK);
    CHECK((g_mcp[0x002] >> 5) == 0);                  /* OPMOD = normal FD */
    CHECK(mem32(0x004) == 0x003E0F0Fu);               /* NBTCFG 500k */
    CHECK(mem32(0x008) == 0x000E0303u);               /* DBTCFG 2M */
    CHECK(mem32(0x00C) == 0x02020F00u);               /* TDC auto, TDCO 15, EDGFLTEN */
    CHECK((mem32(0x000) & (1u << 20)) && !(mem32(0x000) & (1u << 19)) && (mem32(0x000) & (1u << 16)));
    CHECK(mem32(0x050) == 0x07200000u);               /* TXQ 8 x 8 B, 3 attempts */
    CHECK(mem32(0x05C) == 0xE3200080u);               /* FIFO1 TX 4 x 64 B */
    CHECK(mem32(0x068) == 0x0F000009u);               /* FIFO2 RX 16 x 8 B */
    CHECK(mem32(0x074) == 0xE3000009u);               /* FIFO3 RX 4 x 64 B */
    CHECK(g_mcp[0x1D0] == 0x82 && mem32(0x1F0) == 0x120 && mem32(0x1F4) == 0x400007E0u);
    CHECK(g_mcp[0x1D1] == 0x83 && mem32(0x1F8) == 0x142 && mem32(0x1FC) == 0x400007FFu);
    CHECK(g_mcp[0xE04] == 0x40 && g_mcp[0xE05] == 0x00 && g_mcp[0xE07] == 0x03);
    CHECK(mem32(0xE0C) == 7);                         /* ECC on, SEC + DED interrupts */
    CHECK(mem32(0x01C) == 0xB9020000u);               /* IE: IVM CERR SERR RXOV ECC RX */

    /* Oscillator never ready -> timeout. */
    fake_mcp_reset();
    g_mcp[0xE01] = 0;
    CHECK(mcp_init() == APP_ERR_TIMEOUT);

    /* Classic send into the TXQ. */
    fake_mcp_reset();
    CHECK(mcp_init() == APP_OK);
    g_mcp[0x054] = 0x01;          /* TXQ not full */
    set32(0x058, 0x010);          /* UA -> RAM 0x410 */
    can_msg_t m = { .id = 0x101, .dlc = 8, .data = { 1, 2, 3, 4, 5, 6, 7, 8 } };
    CHECK(mcp_send(&m) == APP_OK);
    CHECK(mem32(0x410) == 0x101 && mem32(0x414) == 0x08);
    CHECK(g_mcp[0x418] == 1 && g_mcp[0x41F] == 8);
    CHECK(g_mcp[0x051] == 0x03);  /* UINC | TXREQ */
    g_mcp[0x054] = 0x00;          /* full */
    CHECK(mcp_send(&m) == APP_ERR);

    /* FD send into FIFO1: 20 bytes -> DLC 11, FDF + BRS. */
    g_mcp[0x060] = 0x01;
    set32(0x064, 0x040);
    mcp_frame_t fd = { .id = 0x141, .fdf = true, .brs = true, .len = 20 };
    for (int i = 0; i < 20; i++) fd.data[i] = (uint8_t)(0xA0 + i);
    CHECK(mcp_send_fd(&fd) == APP_OK);
    CHECK(mem32(0x440) == 0x141 && mem32(0x444) == 0xCBu);
    CHECK(g_mcp[0x448] == 0xA0 && g_mcp[0x45B] == 0xB3);
    CHECK(g_mcp[0x05D] == 0x03);

    /* Receive a classic frame from FIFO2. */
    mcp_frame_t f;
    CHECK(mcp_receive(&f) == APP_ERR_EMPTY);
    g_mcp[0x06C] = 0x01;
    set32(0x070, 0x100);
    set32(0x500, 0x131);
    set32(0x504, 0x08);
    for (int i = 0; i < 8; i++) g_mcp[0x508 + i] = (uint8_t)(0x10 + i);
    CHECK(mcp_receive(&f) == APP_OK);
    CHECK(f.id == 0x131 && !f.ext && !f.fdf && f.len == 8 && f.data[7] == 0x17);
    CHECK(g_mcp[0x069] == 0x01);  /* UINC */
    g_mcp[0x06C] = 0x00;

    /* Receive an extended-ID FD frame from FIFO3. */
    uint32_t xid = 0x18DAF110u;
    g_mcp[0x078] = 0x01;
    set32(0x07C, 0x200);
    set32(0x600, ((xid >> 18) & 0x7FFu) | ((xid & 0x3FFFFu) << 11));
    set32(0x604, 0xD0u | 15u);    /* FDF BRS IDE DLC 15 */
    g_mcp[0x608 + 63] = 0x5A;
    CHECK(mcp_receive(&f) == APP_OK);
    CHECK(f.id == xid && f.ext && f.fdf && f.brs && f.len == 64 && f.data[63] == 0x5A);

    /* Service: bus error + RX overflow on FIFO2, TEC 128 (error passive). */
    mcp_status_t s;
    memset(&s, 0, sizeof s);
    set32(0x01C, (mem32(0x01C) & 0xFFFF0000u) | (1u << 13) | (1u << 11));
    set32(0x028, 1u << 2);
    set32(0x034, (1u << 20) | (128u << 8));
    CHECK(mcp_service(&s) == APP_OK);
    CHECK(s.bus_errors == 1 && s.rx_overflows == 1 && s.tec == 128 && s.error_passive && !s.bus_off);
    CHECK(g_mcp[0x01D] == 0xDF);  /* CERRIF written 0, others written 1 */
}

/* ---- BLE: CTS, ANCS, phone link ---------------------------------------------------------- */
static struct {
    int alerts;
    ancs_alert_kind_t kind;
    char name[80];
    int dismissed;
    int times;
    cts_time_t t;
    bool connected, ancs_ready;
} g_ph;

static void ph_alert(void *ctx, ancs_alert_kind_t kind, const char *name, uint8_t len)
{
    (void)ctx;
    g_ph.alerts++;
    g_ph.kind = kind;
    memcpy(g_ph.name, name, len);
    g_ph.name[len] = '\0';
}
static void ph_dismissed(void *ctx) { (void)ctx; g_ph.dismissed++; }
static void ph_time(void *ctx, const cts_time_t *t) { (void)ctx; g_ph.times++; g_ph.t = *t; }
static void ph_link(void *ctx, bool c, bool a) { (void)ctx; g_ph.connected = c; g_ph.ancs_ready = a; }

static void test_cts(void)
{
    puts("cts");
    cts_time_t t;
    const uint8_t ok[10] = { 0xEA, 0x07, 12, 5, 14, 30, 59, 6, 0, 0 }; /* 2026-12-05 14:30:59 Sat */
    CHECK(cts_parse_current_time(ok, 10, &t));
    CHECK(t.year == 2026 && t.month == 12 && t.day == 5 && t.hour == 14 && t.minute == 30 && t.second == 59);
    CHECK(t.day_of_week == 6);
    CHECK(!cts_parse_current_time(ok, 9, &t));
    const uint8_t feb30[10] = { 0xEA, 0x07, 2, 30, 0, 0, 0, 0, 0, 0 };
    CHECK(!cts_parse_current_time(feb30, 10, &t));
    const uint8_t leap[10] = { 0xEC, 0x07, 2, 29, 0, 0, 0, 2, 0, 0 };  /* 2028-02-29 */
    CHECK(cts_parse_current_time(leap, 10, &t));
    const uint8_t hour24[10] = { 0xEA, 0x07, 1, 1, 24, 0, 0, 0, 0, 0 };
    CHECK(!cts_parse_current_time(hour24, 10, &t));
}

static void ns_event(uint16_t h, uint8_t evt, uint8_t flags, uint8_t cat, uint32_t uid)
{
    uint8_t d[8] = { evt, flags, cat, 1, (uint8_t)uid, (uint8_t)(uid >> 8), (uint8_t)(uid >> 16), (uint8_t)(uid >> 24) };
    phone_on_notification(h, d, 8);
}

static void test_phone(void)
{
    puts("phone/ancs");
    fake_ble_reset();
    memset(&g_ph, 0, sizeof g_ph);
    phone_cb_t cb = { .on_alert = ph_alert, .on_call_dismissed = ph_dismissed, .on_time = ph_time, .on_link = ph_link };
    phone_init(&cb);
    uint32_t now = 1000;
    phone_task(now);
    phone_start();
    CHECK(g_ble.adv_starts == 1 && phone_state() == PHONE_ADVERTISING);

    phone_on_connected(0x40);
    CHECK(g_ble.security_requests == 1 && phone_state() == PHONE_SECURING && g_ph.connected);
    phone_on_encrypted(true);
    CHECK(g_ble.last == FB_DISC_SVC && ble_uuid_eq(&g_ble.uuid, &BLE_UUID_ANCS_SERVICE));

    /* ANCS service 0x30..0x3F */
    phone_on_service_found(&BLE_UUID_ANCS_SERVICE, 0x30, 0x3F);
    phone_on_gatt_complete(0);
    CHECK(g_ble.last == FB_DISC_CHARS && g_ble.start == 0x30 && g_ble.end == 0x3F);
    phone_on_char_found(&BLE_UUID_ANCS_NOTIF_SOURCE, 0x32, 0x10);
    phone_on_char_found(&BLE_UUID_ANCS_CONTROL_POINT, 0x35, 0x08);
    phone_on_char_found(&BLE_UUID_ANCS_DATA_SOURCE, 0x37, 0x10);
    phone_on_gatt_complete(0);
    CHECK(g_ble.last == FB_DISC_DESC);
    const ble_uuid_t cccd = BLE_UUID16(BLE_UUID16_CCCD);
    phone_on_descriptor_found(&cccd, 0x33);
    phone_on_descriptor_found(&cccd, 0x38);
    phone_on_gatt_complete(0);
    /* Data Source subscribed first, then Notification Source. */
    CHECK(g_ble.last == FB_WRITE && g_ble.handle == 0x38 && g_ble.data[0] == 1 && g_ble.data[1] == 0);
    phone_on_gatt_complete(0);
    CHECK(g_ble.last == FB_WRITE && g_ble.handle == 0x33);
    phone_on_gatt_complete(0);
    CHECK(phone_ancs_ready());
    CHECK(g_ble.last == FB_DISC_SVC && ble_uuid_is16(&g_ble.uuid, BLE_UUID16_CTS_SERVICE));

    /* CTS 0x50..0x55, Current Time 0x52 (read + notify), CCCD 0x53 */
    const ble_uuid_t cts_svc = BLE_UUID16(BLE_UUID16_CTS_SERVICE);
    const ble_uuid_t ct = BLE_UUID16(BLE_UUID16_CURRENT_TIME);
    phone_on_service_found(&cts_svc, 0x50, 0x55);
    phone_on_gatt_complete(0);
    phone_on_char_found(&ct, 0x52, 0x12);
    phone_on_gatt_complete(0);
    CHECK(g_ble.last == FB_DISC_DESC);
    phone_on_descriptor_found(&cccd, 0x53);
    phone_on_gatt_complete(0);
    CHECK(g_ble.last == FB_READ && g_ble.handle == 0x52);
    const uint8_t tv[10] = { 0xEA, 0x07, 12, 5, 7, 45, 0, 6, 0, 0 };
    phone_on_read_value(tv, 10);
    CHECK(g_ph.times == 1 && g_ph.t.hour == 7 && g_ph.t.minute == 45);
    phone_on_gatt_complete(0);
    CHECK(g_ble.last == FB_WRITE && g_ble.handle == 0x53);
    phone_on_gatt_complete(0);
    CHECK(phone_state() == PHONE_READY && g_ph.ancs_ready);

    /* Time change notification. */
    const uint8_t tv2[10] = { 0xEA, 0x07, 12, 5, 8, 0, 0, 6, 0, CTS_ADJ_DST };
    phone_on_notification(0x52, tv2, 10);
    CHECK(g_ph.times == 2 && g_ph.t.hour == 8);

    /* Pre-existing notifications are ignored. */
    unsigned ops = g_ble.ops;
    ns_event(0x32, ANCS_EVT_ADDED, ANCS_FLAG_PRE_EXISTING, ANCS_CAT_SOCIAL, 3);
    phone_task(now += 50);
    CHECK(g_ble.ops == ops);

    /* Incoming call uid 7 -> Get Attributes (Title, max 64). */
    ns_event(0x32, ANCS_EVT_ADDED, 0, ANCS_CAT_INCOMING_CALL, 7);
    phone_task(now += 50);
    const uint8_t want_call[8] = { 0x00, 7, 0, 0, 0, ANCS_ATTR_TITLE, 64, 0 };
    CHECK(g_ble.last == FB_WRITE && g_ble.handle == 0x35 && g_ble.len == 8 && memcmp(g_ble.data, want_call, 8) == 0);
    phone_on_gatt_complete(0);
    /* Reply split over two notifications, split inside the attribute header and data. */
    const uint8_t ds1[] = { 0x00, 7, 0, 0, 0, ANCS_ATTR_TITLE, 3 };
    const uint8_t ds2[] = { 0, 'B', 'o', 'b' };
    phone_on_notification(0x37, ds1, sizeof ds1);
    CHECK(g_ph.alerts == 0);
    phone_on_notification(0x37, ds2, sizeof ds2);
    CHECK(g_ph.alerts == 1 && g_ph.kind == ANCS_ALERT_INCOMING_CALL && strcmp(g_ph.name, "Bob") == 0);

    /* Decline the call: Perform Notification Action, negative. */
    CHECK(phone_decline_call());
    const uint8_t want_decline[6] = { 0x02, 7, 0, 0, 0, ANCS_ACTION_NEGATIVE };
    CHECK(g_ble.len == 6 && memcmp(g_ble.data, want_decline, 6) == 0);
    phone_on_gatt_complete(0);
    ns_event(0x32, ANCS_EVT_REMOVED, 0, ANCS_CAT_INCOMING_CALL, 7);
    CHECK(g_ph.dismissed == 1);
    CHECK(!phone_decline_call()); /* no call now */

    /* Text from Messages uid 9: AppIdentifier + Title. */
    ns_event(0x32, ANCS_EVT_ADDED, 0, ANCS_CAT_SOCIAL, 9);
    phone_task(now += 50);
    const uint8_t want_text[9] = { 0x00, 9, 0, 0, 0, ANCS_ATTR_APP_ID, ANCS_ATTR_TITLE, 64, 0 };
    CHECK(g_ble.len == 9 && memcmp(g_ble.data, want_text, 9) == 0);
    phone_on_gatt_complete(0);
    uint8_t ds[64];
    uint16_t n = 0;
    ds[n++] = 0; ds[n++] = 9; ds[n++] = 0; ds[n++] = 0; ds[n++] = 0;
    ds[n++] = ANCS_ATTR_APP_ID; ds[n++] = 19; ds[n++] = 0;
    memcpy(&ds[n], "com.apple.MobileSMS", 19); n += 19;
    ds[n++] = ANCS_ATTR_TITLE; ds[n++] = 5; ds[n++] = 0;
    memcpy(&ds[n], "Alice", 5); n += 5;
    for (uint16_t i = 0; i < n; i++) {
        phone_on_notification(0x37, &ds[i], 1); /* worst case: one byte per notification */
    }
    CHECK(g_ph.alerts == 2 && g_ph.kind == ANCS_ALERT_TEXT && strcmp(g_ph.name, "Alice") == 0);

    /* Social notification from another app: no alert. */
    ns_event(0x32, ANCS_EVT_ADDED, 0, ANCS_CAT_SOCIAL, 10);
    phone_task(now += 50);
    phone_on_gatt_complete(0);
    n = 0;
    ds[n++] = 0; ds[n++] = 10; ds[n++] = 0; ds[n++] = 0; ds[n++] = 0;
    ds[n++] = ANCS_ATTR_APP_ID; ds[n++] = 5; ds[n++] = 0;
    memcpy(&ds[n], "com.x", 5); n += 5;
    ds[n++] = ANCS_ATTR_TITLE; ds[n++] = 1; ds[n++] = 0; ds[n++] = 'Z';
    phone_on_notification(0x37, ds, n);
    CHECK(g_ph.alerts == 2);

    /* Control Point error (notification already gone): request dropped, next one proceeds. */
    ns_event(0x32, ANCS_EVT_ADDED, 0, ANCS_CAT_MISSED_CALL, 11);
    ns_event(0x32, ANCS_EVT_ADDED, 0, ANCS_CAT_MISSED_CALL, 12);
    phone_task(now += 50);
    phone_on_gatt_complete(0xA2);
    phone_task(now += 50);
    CHECK(g_ble.data[1] == 12);
    phone_on_gatt_complete(0);
    const uint8_t ds_m[] = { 0x00, 12, 0, 0, 0, ANCS_ATTR_TITLE, 3, 0, 'M', 'o', 'm' };
    phone_on_notification(0x37, ds_m, sizeof ds_m);
    CHECK(g_ph.alerts == 3 && g_ph.kind == ANCS_ALERT_MISSED_CALL && strcmp(g_ph.name, "Mom") == 0);

    /* No reply: request times out and the queue moves on. */
    ns_event(0x32, ANCS_EVT_ADDED, 0, ANCS_CAT_MISSED_CALL, 20);
    ns_event(0x32, ANCS_EVT_ADDED, 0, ANCS_CAT_MISSED_CALL, 21);
    phone_task(now += 50);
    phone_on_gatt_complete(0);
    phone_task(now += ANCS_REPLY_TIMEOUT_MS + 1);
    phone_task(now += 50);
    CHECK(g_ble.data[1] == 21);
    phone_on_gatt_complete(0);

    /* GATT procedure never completes -> disconnect. */
    ns_event(0x32, ANCS_EVT_ADDED, 0, ANCS_CAT_MISSED_CALL, 30);
    phone_task(now += ANCS_REPLY_TIMEOUT_MS + 1); /* clears the outstanding reply wait */
    phone_task(now += 50);                        /* sends request for uid 30 */
    phone_task(now += PHONE_GATT_TIMEOUT_MS + 1);
    CHECK(g_ble.disconnects == 1);

    /* Disconnect -> advertising again, link down. */
    phone_on_disconnected(0x08);
    CHECK(!g_ph.connected && !phone_ancs_ready() && phone_state() == PHONE_ADVERTISING && g_ble.adv_starts == 2);

    /* Reconnect where the phone has no ANCS (not bonded yet) and the stack refuses a procedure. */
    phone_on_connected(0x41);
    phone_on_encrypted(true);
    phone_on_gatt_complete(0);  /* ANCS service not found */
    CHECK(ble_uuid_is16(&g_ble.uuid, BLE_UUID16_CTS_SERVICE));
    g_ble.accept = false;
    phone_on_service_found(&cts_svc, 0x50, 0x55);
    phone_on_gatt_complete(0);  /* chars discovery refused -> READY without CTS */
    CHECK(phone_state() == PHONE_READY && !phone_ancs_ready());
    g_ble.accept = true;

    /* Security never completes -> disconnect after 30 s. */
    phone_on_disconnected(0x13);
    phone_on_connected(0x42);
    unsigned d0 = g_ble.disconnects;
    phone_task(now += 30001);
    CHECK(g_ble.disconnects == d0 + 1);
}

/* ---- bring-up ------------------------------------------------------------------------------- */

static void bu_fresh(void)
{
    fake_port_reset();
    fake_mcp_reset();
    fake_flash_reset();
    fake_bu_reset();
    g_mcp_loopback = true;
    g_bu.int_wired = true;
    g_mcp[0x054] = 0x01;     /* TXQ not full */
    set32(0x058, 0x010);     /* TXQ UA */
    set32(0x070, 0x100);     /* FIFO2 UA */
}

static void test_bringup(void)
{
    puts("bringup");

    /* Limits. */
    CHECK(bu_eval_range(3300, BU_VDDA_MIN_MV, BU_VDDA_MAX_MV) == BU_PASS);
    CHECK(bu_eval_range(3199, BU_VDDA_MIN_MV, BU_VDDA_MAX_MV) == BU_FAIL);
    CHECK(bu_eval_range(16001, BU_VIN_MIN_MV, BU_VIN_MAX_MV) == BU_FAIL);
    CHECK(bu_lse_ok(32768000u) && bu_lse_ok(32768000u + 16384u) && bu_lse_ok(32768000u - 16384u));
    CHECK(!bu_lse_ok(32768000u + 16385u) && !bu_lse_ok(0));

    /* LED: 1 Hz while running, on when passed, N blinks + 1.5 s gap on failure. */
    CHECK(bu_led_state(NULL, 0) && !bu_led_state(NULL, 600));
    bu_report_t rep;
    bu_report_clear(&rep);
    bu_report_set(&rep, BU_CHK_CAN_BUS, BU_WARN);
    CHECK(rep.n_warn == 1 && rep.n_fail == 0 && bu_led_state(&rep, 1234));
    bu_report_set(&rep, BU_CHK_FRAM, BU_FAIL);
    bu_report_set(&rep, BU_CHK_VIN, BU_FAIL);
    CHECK(rep.n_fail == 2 && rep.first_fail == BU_CHK_VIN);
    CHECK(bu_led_state(&rep, 0) && !bu_led_state(&rep, 300) && bu_led_state(&rep, 500));
    CHECK(bu_led_state(&rep, 1000) && !bu_led_state(&rep, 1250) && !bu_led_state(&rep, 2000));
    CHECK(bu_led_state(&rep, 3000)); /* cycle = 3 x 500 + 1500 */

    /* Monitor line. */
    CHECK(bu_centihz(10000) == 10000 && bu_centihz(30000) == 3333 && bu_centihz(0) == 0);
    bu_live_t v = { .vdda_mv = 3301, .vin_mv = 12604, .aux_mv = 0, .oilt_raw = 4095,
                    .pins = BU_PIN_NEUTRAL | BU_PIN_TURN_L_N | BU_PIN_TURN_R_N | BU_PIN_CAN_INT_N,
                    .spd_period_us = 10000, .spd_count = 5 };
    char line[200];
    int n = bu_format_live(line, sizeof line, &v);
    CHECK(n > 0 && (size_t)n < sizeof line);
    CHECK(strstr(line, "VIN 12.60V") && strstr(line, "VDDA 3.30V") && strstr(line, "OILT OPEN"));
    CHECK(strstr(line, "N1 OIL0 HI1 L0 R0 INT0") != NULL);
    CHECK(strstr(line, "SPD 100.00Hz #5") && strstr(line, "RPM 0.00Hz #0"));
    v.oilt_raw = 2470; /* about 1520 ohm */
    bu_format_live(line, sizeof line, &v);
    CHECK(strstr(line, "OILT 15") != NULL && strstr(line, "R ") != NULL);

    /* FRAM: passes and leaves the scratch area as it was. */
    bu_fresh();
    for (int i = 0; i < 256; i++) g_fram[0x7F00 + i] = (uint8_t)(i ^ 0x33);
    CHECK(bu_check_fram() == BU_PASS);
    int same = 1;
    for (int i = 0; i < 256; i++) same &= g_fram[0x7F00 + i] == (uint8_t)(i ^ 0x33);
    CHECK(same);
    g_fram_fail_reads = 1;
    CHECK(bu_check_fram() == BU_FAIL);

    /* Flash: passes and leaves the reserved test sector erased; the sector before it is untouched;
     * a bad cell fails. */
    bu_fresh();
    g_flash[0xFFEFFF] = 0x12;
    g_flash[0xFFF000] = 0x34;
    CHECK(bu_check_flash() == BU_PASS);
    CHECK(g_flash[0xFFEFFF] == 0x12);
    int blank = 1;
    for (uint32_t i = 0xFFF000u; i <= 0xFFFFFFu; i++) blank &= g_flash[i] == 0xFF;
    CHECK(blank);
    bu_fresh();
    g_flash_bad_addr = 0xFFF010;
    CHECK(bu_check_flash() == BU_FAIL);

    /* CAN controller loopback and the INT line. */
    bool int_seen = false;
    bu_fresh();
    CHECK(bu_check_can_ctrl(&int_seen) == BU_PASS && int_seen);
    CHECK((g_mcp[0x002] >> 5) == 2);               /* internal loopback mode */
    bu_fresh();
    g_bu.int_wired = false;
    CHECK(bu_check_can_ctrl(&int_seen) == BU_PASS && !int_seen);
    bu_fresh();
    g_mcp_loopback = false;                         /* frame never comes back */
    CHECK(bu_check_can_ctrl(&int_seen) == BU_FAIL);
    bu_fresh();
    g_mcp[0xE01] = 0;                               /* oscillator dead */
    CHECK(bu_check_can_ctrl(&int_seen) == BU_FAIL);

    /* CAN bus: TEC 0 after sending = acknowledged; TEC > 0 = nobody listening (warning). */
    bu_fresh();
    CHECK(bu_check_can_bus() == BU_PASS);
    bu_fresh();
    g_mcp[0x035] = 24;
    CHECK(bu_check_can_bus() == BU_WARN);

    /* Whole run: checks 1-8 now, BLE finished by bringup_poll(). */
    bu_fresh();
    bringup_init();
    bringup_run_checks(&rep);
    CHECK(rep.n_fail == 0 && rep.first_fail == 0);
    for (int c = 1; c < BU_CHK_BLE; c++) CHECK(rep.result[c] == BU_PASS);
    CHECK(rep.result[BU_CHK_BLE] == BU_NOT_RUN);
    g_bu.ble_state = BU_BLE_STARTING;
    bringup_poll(&rep, 20000);                      /* asks at once: still starting */
    CHECK(rep.result[BU_CHK_BLE] == BU_NOT_RUN && g_bu.ble_polls == 1);
    bringup_poll(&rep, 20050);                      /* not asked again before 100 ms */
    CHECK(g_bu.ble_polls == 1);
    g_bu.ble_state = BU_BLE_ADVERTISING;
    bringup_poll(&rep, 20100);
    CHECK(rep.result[BU_CHK_BLE] == BU_PASS && rep.n_fail == 0 && g_bu.led);

    /* BLE never starts: FAIL after the timeout. Stack error: FAIL at once. */
    bu_fresh();
    bringup_run_checks(&rep);
    g_bu.ble_state = BU_BLE_STARTING;
    for (uint32_t t = 0; t < BU_BLE_TIMEOUT_MS; t += 100u) bringup_poll(&rep, 30000u + t);
    CHECK(rep.result[BU_CHK_BLE] == BU_NOT_RUN);
    bringup_poll(&rep, 30000u + BU_BLE_TIMEOUT_MS);
    CHECK(rep.result[BU_CHK_BLE] == BU_FAIL && rep.first_fail == BU_CHK_BLE);
    bu_fresh();
    bringup_run_checks(&rep);
    g_bu.ble_state = BU_BLE_FAILED;
    bringup_poll(&rep, 40000);
    CHECK(rep.result[BU_CHK_BLE] == BU_FAIL);

    bu_fresh();
    g_bu.lse_millihz = 32800000u;                   /* ~977 ppm off */
    g_bu.adc.vin = 1000;                            /* ~4.5 V */
    g_mcp[0x035] = 8;
    bringup_run_checks(&rep);
    CHECK(rep.result[BU_CHK_CLOCKS] == BU_FAIL && rep.result[BU_CHK_VIN] == BU_FAIL);
    CHECK(rep.result[BU_CHK_CAN_BUS] == BU_WARN && rep.first_fail == BU_CHK_CLOCKS && rep.n_fail == 2);

    /* Live monitor: LED follows the report, speed edges are measured, received frames are drained. */
    bu_report_clear(&rep);
    g_bu.ble_state = BU_BLE_ADVERTISING;
    bringup_init();
    for (uint32_t i = 0; i < 6; i++) bringup_on_capture(1, 1000u + i * 10000u);
    g_bu.now_us = 1000u + 5u * 10000u + 100u;
    bringup_poll(&rep, 50000);   /* BLE resolves (advertising), summary, LED on */
    CHECK(g_bu.led);
    bringup_poll(&rep, 50300);   /* prints one monitor line */
    bringup_poll(&rep, 51000);   /* sends the 1 Hz frame; loopback puts it in FIFO2 */
    bringup_poll(&rep, 51001);   /* prints and drains it */
    CHECK((g_mcp[0x06C] & 0x01) == 0);
}

int main(void)
{
    test_crc32();
    test_fram();
    test_rec_store();
    test_settings();
    test_odometer();
    test_fault_log();
    test_pulse_meter();
    test_analog();
    test_debounce_turn();
    test_warnings();
    test_can_msgs();
    test_spiflash_busy();
    test_mcp2518fd();
    test_cts();
    test_phone();
    test_bringup();
    printf("\n%d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
