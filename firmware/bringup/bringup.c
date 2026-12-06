/* bringup.c - see bringup.h and CHECKLIST.md. */

/* Only built in the BRINGUP configuration (and the host tests, which define BRINGUP too). The bringup/
 * folder is linked into every CubeIDE build configuration; this keeps it out of the normal firmware. */
#ifdef BRINGUP
#include "bringup.h"

#include <stdio.h>
#include <string.h>

#include "../app/can/can_msgs.h"
#include "../app/drivers/fram.h"
#include "../app/drivers/mcp2518fd.h"
#include "../app/drivers/spiflash.h"
#include "../app/inputs/analog.h"
#include "../app/inputs/pulse_meter.h"
#include "../app/port.h"

#define BLE_NAME "CB750"   /* the normal app_ble.c advertising name */

static const char *const k_names[BU_CHK_COUNT + 1] = {
    "", "Clocks", "VDDA 3V3", "VIN", "FRAM", "Flash", "CAN ctrl", "CAN INT", "CAN bus", "BLE",
};
static const char *const k_res[] = { "PASS", "WARN", "FAIL", "----" };

#define BU_PM_AVG 4u
static pulse_meter_t s_spd, s_rpm;
static volatile uint32_t s_spd_buf[BU_PM_AVG], s_rpm_buf[BU_PM_AVG];

/* ---- small helpers ------------------------------------------------------------------------ */

static void wait_ms(uint32_t ms)
{
    uint32_t t0 = port_millis();
    while ((uint32_t)(port_millis() - t0) < ms) {
    }
}

static void report_line(bu_report_t *rep, bu_check_t c, bu_result_t r, const char *detail)
{
    bu_report_set(rep, c, r);
    port_log("  [%s] %-9s %s\r\n", k_res[r], k_names[c], detail);
}

static void fmt_mv(char *b, size_t n, uint32_t mv)
{
    snprintf(b, n, "%lu.%02luV", (unsigned long)(mv / 1000u), (unsigned long)((mv % 1000u) / 10u));
}

static void fmt_hz(char *b, size_t n, uint32_t centihz)
{
    snprintf(b, n, "%lu.%02luHz", (unsigned long)(centihz / 100u), (unsigned long)(centihz % 100u));
}

/* ---- pure pieces -------------------------------------------------------------------------- */

bu_result_t bu_eval_range(uint32_t value, uint32_t min, uint32_t max)
{
    return (value >= min && value <= max) ? BU_PASS : BU_FAIL;
}

bool bu_lse_ok(uint32_t millihz)
{
    if (millihz == 0) {
        return false;
    }
    int64_t err = (int64_t)millihz - (int64_t)BU_LSE_NOM_MILLIHZ;
    if (err < 0) {
        err = -err;
    }
    return (uint64_t)err * 1000000u <= (uint64_t)BU_LSE_TOL_PPM * BU_LSE_NOM_MILLIHZ;
}

void bu_report_clear(bu_report_t *rep)
{
    memset(rep, 0, sizeof *rep);
    for (unsigned i = 0; i <= BU_CHK_COUNT; i++) {
        rep->result[i] = BU_NOT_RUN;
    }
}

void bu_report_set(bu_report_t *rep, bu_check_t chk, bu_result_t r)
{
    if (chk < 1 || chk > BU_CHK_COUNT) {
        return;
    }
    rep->result[chk] = r;
    if (r == BU_FAIL) {
        rep->n_fail++;
        if (rep->first_fail == 0 || chk < rep->first_fail) {
            rep->first_fail = (uint8_t)chk;
        }
    } else if (r == BU_WARN) {
        rep->n_warn++;
    }
}

bool bu_led_state(const bu_report_t *rep, uint32_t t_ms)
{
    if (rep == NULL) {
        return (t_ms % 1000u) < 500u;
    }
    if (rep->n_fail == 0) {
        return true;
    }
    uint32_t code = rep->first_fail;
    uint32_t blinks = code * 500u;
    uint32_t pos = t_ms % (blinks + 1500u);
    return pos < blinks && (pos % 500u) < 250u;
}

uint32_t bu_centihz(uint32_t period_us)
{
    if (period_us == 0) {
        return 0;
    }
    return (uint32_t)((100000000ull + period_us / 2u) / period_us);
}

int bu_format_live(char *buf, size_t n, const bu_live_t *v)
{
    char vin[12], vdda[12], aux[12], oil[24], spd[16], rpm[16];
    fmt_mv(vin, sizeof vin, v->vin_mv);
    fmt_mv(vdda, sizeof vdda, v->vdda_mv);
    fmt_mv(aux, sizeof aux, v->aux_mv);
    fmt_hz(spd, sizeof spd, bu_centihz(v->spd_period_us));
    fmt_hz(rpm, sizeof rpm, bu_centihz(v->rpm_period_us));

    oilt_status_t os;
    int16_t dc = analog_oil_temp_dc(v->oilt_raw, &os);
    if (os == OILT_OPEN) {
        snprintf(oil, sizeof oil, "OPEN");
    } else if (os == OILT_SHORT) {
        snprintf(oil, sizeof oil, "SHORT");
    } else {
        int a = dc < 0 ? -dc : dc;
        snprintf(oil, sizeof oil, "%luR %s%d.%dC", (unsigned long)analog_oil_ntc_ohms(v->oilt_raw),
                 dc < 0 ? "-" : "", a / 10, a % 10);
    }

    uint8_t p = v->pins;
    return snprintf(buf, n,
                    "VIN %s VDDA %s OILT %s AUX %s | N%u OIL%u HI%u L%u R%u INT%u | SPD %s #%lu RPM %s #%lu",
                    vin, vdda, oil, aux,
                    (p & BU_PIN_NEUTRAL) ? 1u : 0u,
                    (p & BU_PIN_OIL_LOW) ? 1u : 0u,
                    (p & BU_PIN_HIBEAM_N) ? 0u : 1u,
                    (p & BU_PIN_TURN_L_N) ? 0u : 1u,
                    (p & BU_PIN_TURN_R_N) ? 0u : 1u,
                    (p & BU_PIN_CAN_INT_N) ? 0u : 1u,
                    spd, (unsigned long)v->spd_count, rpm, (unsigned long)v->rpm_count);
}

/* ---- checks ------------------------------------------------------------------------------- */

static uint8_t pattern(uint32_t i, uint8_t seed)
{
    return (uint8_t)((i * 37u + seed) ^ (i >> 8));
}

bu_result_t bu_check_fram(void)
{
    if (fram_init() != APP_OK) {
        port_log("    FRAM ID wrong or no response\r\n");
        return BU_FAIL;
    }
    static uint8_t save[BU_FRAM_SCRATCH_LEN], buf[BU_FRAM_SCRATCH_LEN], rd[BU_FRAM_SCRATCH_LEN];
    if (fram_read(BU_FRAM_SCRATCH, save, sizeof save) != APP_OK) {
        return BU_FAIL;
    }
    bu_result_t r = BU_PASS;
    static const uint8_t seeds[2] = { 0x5A, 0xA5 };
    for (unsigned s = 0; s < 2 && r == BU_PASS; s++) {
        for (uint32_t i = 0; i < sizeof buf; i++) {
            buf[i] = (uint8_t)(pattern(i, seeds[s]) ^ (s ? 0xFFu : 0x00u));
        }
        if (fram_write(BU_FRAM_SCRATCH, buf, sizeof buf) != APP_OK) {
            r = BU_FAIL;
            break;
        }
        if (fram_read(BU_FRAM_SCRATCH, rd, sizeof rd) != APP_OK || memcmp(rd, buf, sizeof rd) != 0) {
            port_log("    FRAM read-back mismatch\r\n");
            r = BU_FAIL;
        }
    }
    /* Always put the original bytes back. */
    if (fram_write(BU_FRAM_SCRATCH, save, sizeof save) != APP_OK ||
        fram_read(BU_FRAM_SCRATCH, buf, sizeof buf) != APP_OK || memcmp(buf, save, sizeof buf) != 0) {
        port_log("    FRAM restore failed\r\n");
        r = BU_FAIL;
    }
    return r;
}

/* The flash check works one 256-byte page at a time so it fits in the app's small RAM. The test
 * sector is reserved (flash_map.h): nothing is saved first, and it is left erased afterwards. */
#define BU_FLASH_SEED 0x3Cu

static uint8_t s_page[256];

static void flash_pattern_page(uint32_t off)
{
    for (uint32_t i = 0; i < sizeof s_page; i++) {
        s_page[i] = pattern(off + i, BU_FLASH_SEED);
    }
}

/* Sector reads back as all 0xFF (blank) or as the test pattern. */
static bool flash_sector_is(uint32_t addr, bool patterned)
{
    uint8_t rd[sizeof s_page];
    for (uint32_t off = 0; off < SPIFLASH_SECTOR_BYTES; off += sizeof rd) {
        if (spiflash_read(addr + off, rd, sizeof rd) != APP_OK) {
            return false;
        }
        if (patterned) {
            flash_pattern_page(off);
        }
        for (size_t i = 0; i < sizeof rd; i++) {
            if (rd[i] != (patterned ? s_page[i] : 0xFFu)) {
                return false;
            }
        }
    }
    return true;
}

static bool flash_erase_sector(uint32_t addr)
{
    return spiflash_sector_erase_start(addr) == APP_OK && spiflash_wait_ready(1000) == APP_OK &&
           flash_sector_is(addr, false);
}

bu_result_t bu_check_flash(void)
{
    if (spiflash_init() != APP_OK) {
        port_log("    flash JEDEC ID wrong or no response\r\n");
        return BU_FAIL;
    }

    bu_result_t r = BU_PASS;
    if (!flash_erase_sector(BU_FLASH_SCRATCH)) {
        port_log("    flash erase failed\r\n");
        r = BU_FAIL;
    } else {
        bool ok = true;
        for (uint32_t off = 0; off < SPIFLASH_SECTOR_BYTES && ok; off += sizeof s_page) {
            flash_pattern_page(off);
            ok = spiflash_write(BU_FLASH_SCRATCH + off, s_page, sizeof s_page) == APP_OK;
        }
        if (!ok || !flash_sector_is(BU_FLASH_SCRATCH, true)) {
            port_log("    flash program/read-back failed\r\n");
            r = BU_FAIL;
        }
    }
    /* Leave the test sector erased. */
    if (!flash_erase_sector(BU_FLASH_SCRATCH)) {
        port_log("    flash final erase failed\r\n");
        r = BU_FAIL;
    }
    return r;
}

static const uint8_t k_loop_data[8] = { 'B', 'R', 'I', 'N', 'G', 'U', 'P', '!' };

bu_result_t bu_check_can_ctrl(bool *int_seen)
{
    *int_seen = false;
    app_status_t st = mcp_init_loopback();
    if (st != APP_OK) {
        port_log("    MCP2518FD init failed (%d): %s\r\n", (int)st,
                 st == APP_ERR_TIMEOUT ? "oscillator or mode change timeout" : "SPI/register check");
        return BU_FAIL;
    }
    can_msg_t m = { .id = BU_CAN_LOOP_ID, .dlc = 8 };
    memcpy(m.data, k_loop_data, sizeof m.data);
    if (mcp_send(&m) != APP_OK) {
        port_log("    MCP2518FD TX queue refused the frame\r\n");
        return BU_FAIL;
    }
    uint32_t t0 = port_millis();
    while ((uint32_t)(port_millis() - t0) < 100u) {
        if (!(bu_hw_pins() & BU_PIN_CAN_INT_N)) {
            *int_seen = true;
        }
        mcp_frame_t f;
        if (mcp_receive(&f) == APP_OK) {
            if (f.id == BU_CAN_LOOP_ID && !f.fdf && f.len == 8 && memcmp(f.data, k_loop_data, 8) == 0) {
                return BU_PASS;
            }
            port_log("    loopback: unexpected frame 0x%03lX\r\n", (unsigned long)f.id);
        }
    }
    port_log("    loopback frame not received\r\n");
    return BU_FAIL;
}

bu_result_t bu_check_can_bus(void)
{
    if (mcp_init() != APP_OK) {
        port_log("    MCP2518FD init (normal mode) failed\r\n");
        return BU_FAIL;
    }
    mcp_status_t s;
    memset(&s, 0, sizeof s);
    can_msg_t m = { .id = BU_CAN_TEST_ID, .dlc = 8 };
    memcpy(m.data, k_loop_data, sizeof m.data);
    if (mcp_send(&m) != APP_OK) {
        return BU_FAIL;
    }
    wait_ms(50);
    if (mcp_service(&s) != APP_OK) {
        return BU_FAIL;
    }
    if (s.tec == 0 && !s.bus_off) {
        return BU_PASS;
    }
    port_log("    no ACK (TEC %u): connect a USB-CAN adapter or the gauge and check the 120R termination\r\n",
             s.tec);
    return BU_WARN;
}

/* ---- runner ------------------------------------------------------------------------------- */

void bringup_init(void)
{
    /* Generic limits for a signal generator: 50 us blanking (10 kHz max), 2 s timeout. */
    pulse_meter_init(&s_spd, s_spd_buf, BU_PM_AVG, 50u, 2000000u, BU_PM_AVG);
    pulse_meter_init(&s_rpm, s_rpm_buf, BU_PM_AVG, 50u, 2000000u, BU_PM_AVG);
}

void bringup_on_capture(uint8_t ch, uint32_t capture_us)
{
    if (ch == 1u) {
        pulse_meter_edge(&s_spd, capture_us);
    } else if (ch == 2u) {
        pulse_meter_edge(&s_rpm, capture_us);
    }
}

void bringup_run_checks(bu_report_t *rep)
{
    char d[96];
    bu_report_clear(rep);
    port_log("\r\n==== %s ====\r\n", BU_FW_TAG);

    /* 1 clocks */
    bu_hw_led(true);
    bool hse = bu_hw_hse_ready(), lse = bu_hw_lse_ready();
    uint32_t mhz = lse ? bu_hw_lse_millihz() : 0u;
    long ppm = (long)(((int64_t)mhz - (int64_t)BU_LSE_NOM_MILLIHZ) * 1000000 / (int64_t)BU_LSE_NOM_MILLIHZ);
    snprintf(d, sizeof d, "HSE %s, LSE %s %lu.%03lu Hz (%+ld ppm)", hse ? "ok" : "NOT RUNNING",
             lse ? "ok" : "NOT RUNNING", (unsigned long)(mhz / 1000u), (unsigned long)(mhz % 1000u),
             lse ? ppm : 0L);
    report_line(rep, BU_CHK_CLOCKS, (hse && lse && bu_lse_ok(mhz)) ? BU_PASS : BU_FAIL, d);

    /* 2, 3 analog */
    bu_hw_led(false);
    bu_adc_t a;
    if (!bu_hw_adc_read(&a)) {
        report_line(rep, BU_CHK_VDDA, BU_FAIL, "ADC read failed");
        report_line(rep, BU_CHK_VIN, BU_FAIL, "ADC read failed");
    } else {
        uint32_t vdda = analog_vdda_mv(a.vrefint, a.vrefint_cal);
        uint32_t vin = analog_vin_mv(a.vin, vdda);
        snprintf(d, sizeof d, "%lu mV (limits %u-%u)", (unsigned long)vdda, BU_VDDA_MIN_MV, BU_VDDA_MAX_MV);
        report_line(rep, BU_CHK_VDDA, bu_eval_range(vdda, BU_VDDA_MIN_MV, BU_VDDA_MAX_MV), d);
        snprintf(d, sizeof d, "%lu mV (limits %u-%u) - compare with a meter at J1", (unsigned long)vin,
                 BU_VIN_MIN_MV, BU_VIN_MAX_MV);
        report_line(rep, BU_CHK_VIN, bu_eval_range(vin, BU_VIN_MIN_MV, BU_VIN_MAX_MV), d);
    }

    /* 4 FRAM */
    bu_hw_led(true);
    report_line(rep, BU_CHK_FRAM, bu_check_fram(), "ID, write/read 0x7F00-0x7FFF, restored");

    /* 5 flash */
    bu_hw_led(false);
    report_line(rep, BU_CHK_FLASH, bu_check_flash(), "ID, erase/program/read last 4 KB sector, restored");

    /* 6, 7 CAN controller + INT line */
    bu_hw_led(true);
    bool int_seen = false;
    bu_result_t r = bu_check_can_ctrl(&int_seen);
    report_line(rep, BU_CHK_CAN_CTRL, r, "reset, oscillator, SPI, RAM, internal loopback");
    if (r == BU_PASS) {
        report_line(rep, BU_CHK_CAN_INT, int_seen ? BU_PASS : BU_FAIL, "nINT (PA12) low on receive");
    } else {
        port_log("  [----] %-9s skipped (controller failed)\r\n", k_names[BU_CHK_CAN_INT]);
    }

    /* 8 CAN bus */
    bu_hw_led(false);
    report_line(rep, BU_CHK_CAN_BUS, bu_check_can_bus(), "test frame 0x150 acknowledged");

    /* 9 BLE: the stack starts once the main loop runs; bringup_poll() finishes this check. */
    bu_hw_led(false);
    port_log("  [....] %-9s waiting for the stack to start advertising\r\n", k_names[BU_CHK_BLE]);
}

static void print_summary(const bu_report_t *rep)
{
    if (rep->n_fail == 0) {
        port_log("RESULT: PASS (%u warning%s). LED on.\r\n", rep->n_warn, rep->n_warn == 1 ? "" : "s");
    } else {
        port_log("RESULT: FAIL (%u). First failure: %s, LED blinks %u times.\r\n", rep->n_fail,
                 k_names[rep->first_fail], rep->first_fail);
    }
    port_log("Live monitor: N/OIL/HI/L/R/INT = 1 when active. SPD/RPM: input frequency and edge count.\r\n");
}

/* Finish the BLE check. Returns true once it has a result. */
static bool ble_check_done(bu_report_t *rep, uint32_t now_ms)
{
    if (rep->result[BU_CHK_BLE] != BU_NOT_RUN) {
        return true;
    }
    if (!rep->ble_started) {
        rep->ble_started = true;
        rep->ble_t0 = now_ms;
        rep->ble_t_check = now_ms - BU_BLE_POLL_MS;   /* ask straight away */
    }
    uint32_t t_start = rep->ble_t0;
    bu_hw_led(bu_led_state(NULL, now_ms - t_start));   /* 1 Hz blink: still running */
    if ((uint32_t)(now_ms - rep->ble_t_check) < BU_BLE_POLL_MS) {
        return false;
    }
    rep->ble_t_check = now_ms;

    bu_ble_state_t s = bu_hw_ble_state();
    if (s == BU_BLE_ADVERTISING) {
        report_line(rep, BU_CHK_BLE, BU_PASS, "advertising (look for " BLE_NAME " in nRF Connect)");
    } else if (s == BU_BLE_FAILED) {
        report_line(rep, BU_CHK_BLE, BU_FAIL, "the stack reported an error (see the log above)");
    } else if ((uint32_t)(now_ms - t_start) >= BU_BLE_TIMEOUT_MS) {
        report_line(rep, BU_CHK_BLE, BU_FAIL, "not advertising after 5 s (CPU2 stack not running?)");
    } else {
        return false;
    }
    print_summary(rep);
    return true;
}

void bringup_poll(bu_report_t *rep, uint32_t now_ms)
{
    static bool started;
    static uint32_t t_done, t_line, t_tx, t_stat;
    static uint8_t ctr;

    if (!ble_check_done(rep, now_ms)) {
        return;
    }
    if (!started) {
        started = true;
        t_done = t_line = t_tx = t_stat = now_ms;
    }

    bu_hw_led(bu_led_state(rep, now_ms - t_done));

    /* Print every received CAN frame (USB-CAN adapter or gauge). */
    mcp_frame_t f;
    for (int i = 0; i < 8 && mcp_receive(&f) == APP_OK; i++) {
        static char hex[3 * 64 + 1];
        size_t k = 0;
        for (uint8_t j = 0; j < f.len && k + 4 < sizeof hex; j++) {
            k += (size_t)snprintf(hex + k, sizeof hex - k, " %02X", f.data[j]);
        }
        hex[k] = '\0';
        port_log("CAN RX 0x%03lX [%u]%s\r\n", (unsigned long)f.id, f.len, hex);
    }

    if ((uint32_t)(now_ms - t_tx) >= 1000u) {
        t_tx = now_ms;
        can_msg_t m = { .id = BU_CAN_TEST_ID, .dlc = 8 };
        memcpy(m.data, k_loop_data, 7);
        m.data[7] = ctr++;
        (void)mcp_send(&m);
    }

    if ((uint32_t)(now_ms - t_stat) >= 5000u) {
        t_stat = now_ms;
        mcp_status_t s;
        memset(&s, 0, sizeof s);
        if (mcp_service(&s) == APP_OK) {
            port_log("CAN TEC %u REC %u%s%s\r\n", s.tec, s.rec, s.error_passive ? " error-passive" : "",
                     s.bus_off ? " BUS-OFF" : "");
        }
    }

    if ((uint32_t)(now_ms - t_line) >= 250u) {
        t_line = now_ms;
        bu_live_t v;
        memset(&v, 0, sizeof v);
        bu_adc_t a;
        if (bu_hw_adc_read(&a)) {
            v.vdda_mv = analog_vdda_mv(a.vrefint, a.vrefint_cal);
            v.vin_mv = analog_vin_mv(a.vin, v.vdda_mv);
            v.aux_mv = analog_raw_to_mv(a.aux, v.vdda_mv);
            v.oilt_raw = a.oilt;
        }
        v.pins = bu_hw_pins();
        uint32_t us = bu_hw_now_us();
        v.spd_period_us = pulse_meter_period_us(&s_spd, us);
        v.rpm_period_us = pulse_meter_period_us(&s_rpm, us);
        v.spd_count = pulse_meter_count(&s_spd);
        v.rpm_count = pulse_meter_count(&s_rpm);
        static char line[200];
        bu_format_live(line, sizeof line, &v);
        port_log("%s\r\n", line);
    }
}

#else
typedef int bringup_not_built_t; /* avoid an empty translation unit */
#endif /* BRINGUP */
