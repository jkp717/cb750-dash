/*
 * app_main.c - brain application: start-up, periodic jobs, CAN traffic, HAL callbacks.
 *
 * Hand-written; CubeMX does not touch this file. See app_main.h for the two hooks in main.c.
 *
 * Context rules (app/port.h): ISRs (TIM2 capture, EXTI) only record timestamps and set flags.
 * Everything that touches SPI1 (CAN controller, FRAM, flash) runs from app_main_poll().
 *
 * Jobs and rates:
 *    5 ms  switch inputs (debounce)
 *   10 ms  analog (VIN, VDDA, oil temp, AUX), CAN service fallback
 *   20 ms  speed + RPM, odometer, SPEED_RPM frame (50 Hz)
 *   50 ms  warnings, STATUS frame (20 Hz, and at once when a turn lamp or warning changes)
 *  100 ms  BRAIN_HB
 *  500 ms  ELECTRICAL
 *    1 s   ENGINE_CLOCK, ODO, TRIP, SETTINGS; CAN re-init if the controller is down
 *    2 s   MAINT (one item per frame, round robin)
 *    5 s   debug summary on the UART
 */
/* The normal application. Not built in the BRINGUP configuration (bringup_hw_stm32.c runs instead). */
#ifndef BRINGUP

#include "app_main.h"

#include <string.h>

#include "main.h"
#include "adc.h"
#include "rtc.h"
#include "tim.h"

#include "port.h"
#include "can/can_msgs.h"
#include "drivers/fram.h"
#include "drivers/mcp2518fd.h"
#include "drivers/spiflash.h"
#include "inputs/analog.h"
#include "inputs/debounce.h"
#include "inputs/pulse_meter.h"
#include "inputs/turn.h"
#include "logic/warnings.h"
#include "storage/fault_log.h"
#include "storage/odometer.h"
#include "storage/settings.h"
#include "ble/phone.h"
#include "ble_glue.h"

/* ---- Tuning ---------------------------------------------------------------------------------- */

#define DEBOUNCE_SAMPLES     4u       /* x 5 ms = 20 ms */
#define VIN_LPF_SHIFT        6u       /* x 10 ms: ~0.6 s time constant ("~1 s filtered") */
#define OILT_LPF_SHIFT       5u
#define RPM_MAX              15000u   /* blanking: edges faster than this are noise */
#define RPM_MIN              150u     /* slower than this reads as 0 (engine stopped) */
#define VDDA_FALLBACK_MV     3300u

/* Brain fault bits in BRAIN_HB.fault_bits. */
enum {
    FAULT_FRAM      = 1u << 0,  /* FRAM ID check failed */
    FAULT_FLASH     = 1u << 1,  /* SPI flash ID check failed */
    FAULT_SETTINGS  = 1u << 2,  /* settings could not be read; running on defaults */
    FAULT_ODO       = 1u << 3,  /* odometer not saving this power cycle */
    FAULT_CAN       = 1u << 4,  /* CAN controller not running */
};

/* ADC1 scan order (CubeMX ranks 1..4). */
enum { ADC_VIN = 0, ADC_OILT, ADC_AUX, ADC_VREFINT, ADC_N };

/* ---- State ----------------------------------------------------------------------------------- */

static volatile uint16_t s_adc[ADC_N];   /* refreshed continuously by circular DMA */

static pulse_meter_t s_spd;
static pulse_meter_t s_rpm;
static volatile uint32_t s_spd_buf[PULSE_METER_MAX_AVG];   /* averages up to 64 magnets */
static volatile uint32_t s_rpm_buf[PULSE_METER_RPM_AVG];
static turn_t s_turn_l, s_turn_r;
static debounce_t s_neutral, s_oil_low, s_hibeam;
static lpf_t s_vin_lpf, s_oilt_lpf;
static warn_state_t s_warn;
static settings_t s_cfg;

static volatile bool s_can_irq;     /* CAN_INT fell */
static volatile bool s_status_now;  /* a turn lamp changed: send STATUS at once */

static bool s_can_ok;
static uint32_t s_faults;

/* Latest values for the frames and the warning logic. */
static uint16_t s_speed_dkmh;
static uint32_t s_rpm_now;
static bool s_lockout;
static uint32_t s_vin_mv, s_vdda_mv, s_aux_mv;
static int16_t s_oil_dc;
static oilt_status_t s_oilt_status;
static uint32_t s_warn_bits;
static uint8_t s_turn_raw;

/* Clock and phone (set by the BLE code later). */
static bool s_clock_synced;
static bool s_phone_conn, s_phone_bonded;

/* Gauge presence. */
static bool s_gauge_seen;
static uint32_t s_gauge_last_ms;

/* CAN statistics. */
static uint32_t s_tx_drops;
static mcp_status_t s_can_st;

/* Job timers. */
static uint32_t t_5, t_10, t_20, t_50, t_100, t_500, t_1000, t_2000, t_5000;
static uint8_t s_maint_next;

/* ---- Helpers --------------------------------------------------------------------------------- */

/* true once every period_ms; keeps the phase (no drift) and skips missed periods. */
static bool due(uint32_t *last, uint32_t period_ms, uint32_t now)
{
    if ((uint32_t)(now - *last) < period_ms) {
        return false;
    }
    *last += period_ms;
    if ((uint32_t)(now - *last) >= period_ms) {
        *last = now;  /* fell behind (e.g. a long flash erase): don't burst */
    }
    return true;
}

static uint32_t now_us(void)
{
    return htim2.Instance->CNT;
}

/** @brief Why the MCU last reset (RCC_CSR flags; PINRST is set on every reset, so it's checked last). */
static reset_cause_t reset_cause(void)
{
    reset_cause_t r = RESET_UNKNOWN;
    if (__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST)) {
        r = RESET_IWDG;
    } else if (__HAL_RCC_GET_FLAG(RCC_FLAG_WWDGRST)) {
        r = RESET_WWDG;
    } else if (__HAL_RCC_GET_FLAG(RCC_FLAG_LPWRRST)) {
        r = RESET_LOWPOWER;
    } else if (__HAL_RCC_GET_FLAG(RCC_FLAG_BORRST)) {
        r = RESET_POWER;
    } else if (__HAL_RCC_GET_FLAG(RCC_FLAG_SFTRST)) {
        r = RESET_SOFTWARE;
    } else if (__HAL_RCC_GET_FLAG(RCC_FLAG_OBLRST)) {
        r = RESET_OPTBYTE;
    } else if (__HAL_RCC_GET_FLAG(RCC_FLAG_PINRST)) {
        r = RESET_PIN;
    }
    __HAL_RCC_CLEAR_RESET_FLAGS();
    return r;
}

static bool pin_high(GPIO_TypeDef *port, uint16_t pin)
{
    return HAL_GPIO_ReadPin(port, pin) == GPIO_PIN_SET;
}

static void configure_speed_meter(bool first)
{
    speed_meter_cfg_t c = speed_meter_cfg(s_cfg.tyre_circ_mm, s_cfg.speed_ppr);
    if (first) {
        pulse_meter_init(&s_spd, s_spd_buf, (uint8_t)PULSE_METER_MAX_AVG,
                         c.min_period_us, c.timeout_us, c.n_avg);
    } else {
        pulse_meter_configure(&s_spd, c.min_period_us, c.timeout_us, c.n_avg);
    }
}

static void configure_rpm_meter(void)
{
    uint32_t ppr = s_cfg.rpm_ppr ? s_cfg.rpm_ppr : 1u;
    uint32_t min_us = 60000000u / (RPM_MAX * ppr);
    uint32_t timeout_us = 60000000u / (RPM_MIN * ppr);
    pulse_meter_init(&s_rpm, s_rpm_buf, (uint8_t)PULSE_METER_RPM_AVG,
                     min_us, timeout_us, (uint8_t)PULSE_METER_RPM_AVG);
}

static bool gauge_missing(uint32_t now)
{
    return !s_gauge_seen || (uint32_t)(now - s_gauge_last_ms) > CAN_TIMEOUT_MS;
}

/* ---- CAN transmit ---------------------------------------------------------------------------- */

static void can_tx(const can_msg_t *m)
{
    if (!s_can_ok) {
        return;
    }
    if (mcp_send(m) != APP_OK) {
        s_tx_drops++;
    }
}

/* ---- Phone alerts (ble_glue.c -> CAN PHONE_ALERT, segmented) --------------------------------- */

static can_alert_tx_t s_alert;
static can_msg_t s_alert_msg;
static bool s_alert_busy, s_alert_have;
static uint8_t s_alert_id;

/* A new alert replaces one still being sent (the gauge restarts on a new alert_id). */
void app_phone_alert(uint8_t type, const char *text, uint8_t len)
{
    s_alert_id = (uint8_t)((s_alert_id + 1u) & 0x0Fu);
    can_alert_tx_init(&s_alert, s_alert_id, type, text, len);
    s_alert_busy = true;
    s_alert_have = false;
    port_log("phone alert %u, %u bytes\r\n", (unsigned)type, (unsigned)len);
}

/* Send as many segments as the controller's TX queue takes; the rest on the next pass. */
static void alert_pump(void)
{
    while (s_alert_busy && s_can_ok) {
        if (!s_alert_have) {
            if (!can_alert_tx_next(&s_alert, &s_alert_msg)) {
                s_alert_busy = false;
                return;
            }
            s_alert_have = true;
        }
        if (mcp_send(&s_alert_msg) != APP_OK) {
            return;
        }
        s_alert_have = false;
    }
}

static void send_status(uint32_t now)
{
    static uint8_t ctr;
    can_msg_t m;
    uint8_t sys = 0;
    if (s_clock_synced)  sys |= CAN_SYS_CLOCK_SYNCED;
    if (s_phone_conn)    sys |= CAN_SYS_PHONE_CONN;
    if (s_phone_bonded)  sys |= CAN_SYS_PHONE_BONDED;
    if (s_faults & FAULT_FRAM)  sys |= CAN_SYS_FRAM_FAULT;
    if (s_faults & FAULT_FLASH) sys |= CAN_SYS_FLASH_FAULT;
    if (gauge_missing(now))     sys |= CAN_SYS_GAUGE_MISSING;
    can_status_t v = { .warn_bits = (uint16_t)s_warn_bits, .turn_raw = s_turn_raw, .sys_flags = sys };
    can_pack_status(&m, &v, ctr++);
    can_tx(&m);
}

static void send_speed_rpm(void)
{
    static uint8_t ctr;
    can_msg_t m;
    uint8_t flags = 0;
    if (pulse_meter_count(&s_spd) != 0u) flags |= CAN_SR_SPEED_VALID;  /* sensor seen this key-on */
    if (pulse_meter_count(&s_rpm) != 0u) flags |= CAN_SR_RPM_VALID;
    if (s_lockout)                       flags |= CAN_SR_LOCKOUT;
    can_speed_rpm_t v = {
        .speed_dkmh = s_speed_dkmh,
        .rpm = (uint16_t)(s_rpm_now > 0xFFFFu ? 0xFFFFu : s_rpm_now),
        .flags = flags,
    };
    can_pack_speed_rpm(&m, &v, ctr++);
    can_tx(&m);
}

static void send_electrical(void)
{
    static uint8_t ctr;
    can_msg_t m;
    can_electrical_t v = {
        .vin_mv = (uint16_t)s_vin_mv,
        .vdda_mv = (uint16_t)s_vdda_mv,
        .aux_mv = (uint16_t)s_aux_mv,
    };
    can_pack_electrical(&m, &v, ctr++);
    can_tx(&m);
}

static void send_engine_clock(void)
{
    static uint8_t ctr;
    can_msg_t m;
    can_engine_clock_t v = {
        .oil_temp_dc = s_oil_dc,
        .oilt_status = (uint8_t)s_oilt_status,
        .hour = CAN_HOUR_NOT_SYNCED,
    };
    if (s_clock_synced) {
        RTC_TimeTypeDef t;
        RTC_DateTypeDef d;
        if (HAL_RTC_GetTime(&hrtc, &t, RTC_FORMAT_BIN) == HAL_OK) {
            (void)HAL_RTC_GetDate(&hrtc, &d, RTC_FORMAT_BIN); /* unlocks the shadow registers */
            v.hour = t.Hours;
            v.minute = t.Minutes;
            v.second = t.Seconds;
        }
    }
    can_pack_engine_clock(&m, &v, ctr++);
    can_tx(&m);
}

static void send_odo_trip(void)
{
    static uint8_t ctr_odo, ctr_trip;
    const odo_data_t *o = odo_get();
    can_msg_t m;

    can_odo_t vo = { .odo_m = o->odo_m };
    can_pack_odo(&m, &vo, ctr_odo++);
    can_tx(&m);

    can_trip_t vt = { .trip_a_m = o->trip_m[0], .trip_b_m = o->trip_m[1] };
    can_pack_trip(&m, &vt, ctr_trip++);
    can_tx(&m);
}

static void send_maint(unsigned item)
{
    static uint8_t ctr;
    can_msg_t m;
    uint32_t interval = s_cfg.maint_interval_m[item];
    int32_t rem = odo_maint_remaining_m(item, interval);
    uint8_t state;
    if (interval == 0u) {
        state = CAN_MAINT_DISABLED;
    } else if (rem < 0) {
        state = CAN_MAINT_OVERDUE;
    } else if ((uint32_t)rem < interval / 10u) {
        state = CAN_MAINT_DUE_SOON;
    } else {
        state = CAN_MAINT_OK;
    }
    can_maint_t v = { .item = (uint8_t)item, .state = state, .remaining_m = (interval == 0u) ? 0 : rem };
    can_pack_maint(&m, &v, ctr++);
    can_tx(&m);
}

static void send_settings(void)
{
    static uint8_t ctr;
    can_msg_t m;
    can_settings_t v = {
        .units = s_cfg.units,
        .clock_24h = s_cfg.clock_24h,
        .layout = s_cfg.layout,
        .oil_hot_dc = s_cfg.oil_hot_dc,
        .settings_seq = (uint8_t)settings_seq(),
    };
    can_pack_settings(&m, &v, ctr++);
    can_tx(&m);
}

static void send_hb(void)
{
    static uint8_t ctr;
    can_msg_t m;
    can_hb_t v = {
        .ver = { FW_VERSION_MAJOR, FW_VERSION_MINOR, FW_VERSION_PATCH },
        .state = CAN_HB_RUN,
        .fault_bits = (uint16_t)s_faults,
        .extra = 0,
    };
    can_pack_hb(&m, CAN_ID_BRAIN_HB, &v, ctr++);
    can_tx(&m);
}

/* ---- CAN receive ----------------------------------------------------------------------------- */

static void on_gauge_event(const can_gauge_event_t *e)
{
    switch (e->event) {
    case CAN_EV_RESET_TRIP:
        if (s_lockout) {
            port_log("trip reset rejected: riding\r\n");
        } else if (e->arg < ODO_TRIPS) {
            odo_trip_reset(e->arg);
            port_log("trip %u reset\r\n", (unsigned)e->arg);
        }
        break;
    case CAN_EV_RESET_MAINT:
        if (s_lockout) {
            port_log("maint reset rejected: riding\r\n");
        } else if (e->arg < MAINT_ITEMS) {
            odo_maint_reset(e->arg);
            send_maint(e->arg);
            port_log("maint %u reset\r\n", (unsigned)e->arg);
        }
        break;
    case CAN_EV_DECLINE_CALL:
    case CAN_EV_DISMISS_ALERT:
        if (e->event == CAN_EV_DECLINE_CALL) {
            if (!phone_decline_call()) {
                port_log("decline call: no call to decline\r\n");
            }
        }
        /* DISMISS_ALERT only clears the gauge's own display; nothing to tell the phone. */
        break;
    default:
        /* Buttons A/B are handled by the gauge UI. */
        break;
    }
}

/* Returns true if the value fits [lo, hi]. */
static bool in_range(int32_t v, int32_t lo, int32_t hi)
{
    return v >= lo && v <= hi;
}

static void on_setting_set(const can_setting_set_t *s)
{
    if (s_lockout) {
        port_log("setting %u rejected: riding\r\n", (unsigned)s->key);
        send_settings();   /* the gauge sees the unchanged value */
        return;
    }

    settings_t n = s_cfg;
    bool ok = true;
    int32_t v = s->value;

    switch (s->key) {
    case CAN_SET_UNITS:         ok = in_range(v, 0, 1);      if (ok) n.units = (uint8_t)v; break;
    case CAN_SET_CLOCK_24H:     ok = in_range(v, 0, 1);      if (ok) n.clock_24h = (uint8_t)v; break;
    case CAN_SET_LAYOUT:        ok = in_range(v, 0, 255);    if (ok) n.layout = (uint8_t)v; break;
    case CAN_SET_TYRE_CIRC_MM:  ok = in_range(v, 0, 65535);  if (ok) n.tyre_circ_mm = (uint16_t)v; break;
    case CAN_SET_OIL_HOT_DC:    ok = in_range(v, -32768, 32767); if (ok) n.oil_hot_dc = (int16_t)v; break;
    case CAN_SET_LOCKOUT_DKMH:  ok = in_range(v, 0, 65535);  if (ok) n.lockout_dkmh = (uint16_t)v; break;
    case CAN_SET_SPEED_MAGNETS: ok = in_range(v, 0, 255);    if (ok) n.speed_ppr = (uint8_t)v; break;
    case CAN_SET_ODO_KM:
        /* Not a setting: sets the odometer itself. */
        if (in_range(v, 0, 4000000)) {   /* fits u32 metres */
            odo_set_total_m((uint32_t)v * 1000u);
            port_log("odometer set to %ld km\r\n", (long)v);
        } else {
            port_log("odometer value rejected\r\n");
        }
        return;
    default:
        if (s->key >= CAN_SET_MAINT0_KM && s->key < CAN_SET_MAINT0_KM + MAINT_ITEMS) {
            ok = in_range(v, 0, 100000);
            if (ok) n.maint_interval_m[s->key - CAN_SET_MAINT0_KM] = (uint32_t)v * 1000u;
        } else {
            port_log("unknown setting key %u\r\n", (unsigned)s->key);
            return;
        }
        break;
    }

    /* Reject instead of silently replacing: sanitize would swap a bad value for the default. */
    settings_t check = n;
    if (!ok || settings_sanitize(&check)) {
        port_log("setting %u = %ld rejected (out of range)\r\n", (unsigned)s->key, (long)v);
        send_settings();
        return;
    }

    bool speed_changed = n.tyre_circ_mm != s_cfg.tyre_circ_mm || n.speed_ppr != s_cfg.speed_ppr;
    if (settings_save(&n) != APP_OK) {
        port_log("setting %u: FRAM save failed\r\n", (unsigned)s->key);
    }
    s_cfg = n;   /* use the new value even if the save failed; it holds until power-off */
    if (speed_changed) {
        configure_speed_meter(false);
    }
    port_log("setting %u = %ld\r\n", (unsigned)s->key, (long)v);
    send_settings();
}

static void on_frame(const mcp_frame_t *f, uint32_t now)
{
    if (f->ext || f->fdf || f->len > 8u) {
        return;   /* FD frames (firmware update) are not handled yet */
    }
    can_msg_t m;
    m.id = (uint16_t)f->id;
    m.dlc = f->len;
    memcpy(m.data, f->data, 8);

    switch (m.id) {
    case CAN_ID_GAUGE_HB: {
        can_hb_t hb;
        if (can_unpack_hb(&m, CAN_ID_GAUGE_HB, &hb, NULL)) {
            if (!s_gauge_seen) {
                port_log("gauge found, fw %u.%u.%u\r\n", hb.ver[0], hb.ver[1], hb.ver[2]);
            }
            s_gauge_seen = true;
            s_gauge_last_ms = now;
        }
        break;
    }
    case CAN_ID_GAUGE_EVENT: {
        can_gauge_event_t e;
        if (can_unpack_gauge_event(&m, &e, NULL)) {
            on_gauge_event(&e);
        }
        break;
    }
    case CAN_ID_SETTING_SET: {
        can_setting_set_t s;
        if (can_unpack_setting_set(&m, &s, NULL)) {
            on_setting_set(&s);
        }
        break;
    }
    default:
        break;
    }
}

static void can_service(uint32_t now)
{
    if (!s_can_ok) {
        return;
    }
    uint32_t sys_before = s_can_st.sys_errors;
    if (mcp_service(&s_can_st) != APP_OK || s_can_st.sys_errors != sys_before) {
        port_log("CAN: controller error, restarting\r\n");
        s_can_ok = false;
        s_faults |= FAULT_CAN;
        return;
    }
    mcp_frame_t f;
    for (unsigned i = 0; i < 32u; i++) {   /* bounded: FIFO2 holds 16, FIFO3 4 */
        app_status_t st = mcp_receive(&f);
        if (st != APP_OK) {
            break;
        }
        on_frame(&f, now);
    }
}

static void can_start(void)
{
    s_can_ok = (mcp_init() == APP_OK);
    if (s_can_ok) {
        s_faults &= ~(uint32_t)FAULT_CAN;
        port_log("CAN: running, 500 kbps\r\n");
    } else {
        s_faults |= FAULT_CAN;
    }
}

/* ---- Jobs ------------------------------------------------------------------------------------ */

static void job_inputs(void)
{
    (void)debounce_sample(&s_neutral, pin_high(NEUTRAL_GPIO_Port, NEUTRAL_Pin));      /* high = neutral */
    (void)debounce_sample(&s_oil_low, pin_high(OIL_LOW_GPIO_Port, OIL_LOW_Pin));      /* high = low pressure */
    (void)debounce_sample(&s_hibeam, !pin_high(HIBEAM_N_GPIO_Port, HIBEAM_N_Pin));    /* low = high beam on */
}

static void job_analog(void)
{
    uint16_t vin_raw = s_adc[ADC_VIN];
    uint16_t oilt_raw = s_adc[ADC_OILT];
    uint16_t aux_raw = s_adc[ADC_AUX];
    uint16_t vref_raw = s_adc[ADC_VREFINT];

    uint32_t vdda = analog_vdda_mv(vref_raw, *VREFINT_CAL_ADDR);
    if (vdda == 0u) {
        vdda = VDDA_FALLBACK_MV;
    }
    s_vdda_mv = vdda;

    s_vin_mv = (uint32_t)lpf_update(&s_vin_lpf, (int32_t)analog_vin_mv(vin_raw, vdda));

    int32_t oilt_f = lpf_update(&s_oilt_lpf, (int32_t)oilt_raw);
    s_oil_dc = analog_oil_temp_dc((uint16_t)oilt_f, &s_oilt_status);

    s_aux_mv = analog_raw_to_mv(aux_raw, vdda);
}

static void job_speed_rpm(void)
{
    uint32_t t = now_us();
    uint32_t sp = pulse_meter_period_us(&s_spd, t);
    uint32_t mm_s = speed_mm_s_from_period_us(sp, s_cfg.tyre_circ_mm, s_cfg.speed_ppr);
    s_speed_dkmh = speed_mm_s_to_dkmh(mm_s);
    s_lockout = s_speed_dkmh > s_cfg.lockout_dkmh;

    uint32_t rp = pulse_meter_period_us(&s_rpm, t);
    s_rpm_now = rpm_from_period_us(rp, s_cfg.rpm_ppr);

    odo_update(pulse_meter_count(&s_spd), s_cfg.tyre_circ_mm, s_cfg.speed_ppr);
    send_speed_rpm();
}

static void job_warnings(uint32_t dt_ms, uint32_t now)
{
    warn_inputs_t in = {
        .rpm = s_rpm_now,
        .neutral = s_neutral.state,
        .oil_low = s_oil_low.state,
        .hibeam = s_hibeam.state,
        .turn_l_active = turn_active(&s_turn_l, now),
        .turn_r_active = turn_active(&s_turn_r, now),
        .vin_mv = s_vin_mv,
        .oil_temp_dc = s_oil_dc,
        .oilt_status = s_oilt_status,
    };
    s_warn_bits = warnings_update(&s_warn, &in, &s_cfg, dt_ms);
}

static uint8_t turn_raw_now(void)
{
    uint8_t r = 0;
    if (turn_lit(&s_turn_l)) r |= CAN_TURN_L_LIT;
    if (turn_lit(&s_turn_r)) r |= CAN_TURN_R_LIT;
    return r;
}

static void job_led(uint32_t now)
{
    /* Slow blink when healthy, faster with a fault. PB0 is RF-sensitive: never faster than this. */
    static uint32_t last;
    uint32_t period = s_faults ? 250u : 1000u;
    if ((uint32_t)(now - last) >= period) {
        last = now;
        HAL_GPIO_TogglePin(STATUS_LED_GPIO_Port, STATUS_LED_Pin);
    }
}

static void job_log(uint32_t now)
{
    port_log("spd %u.%u km/h  rpm %lu  vin %lu mV  oil %d.%d C (%u)  warn 0x%04lx  faults 0x%02lx  "
             "CAN %s tec %u rec %u drops %lu  gauge %s\r\n",
             (unsigned)(s_speed_dkmh / 10u), (unsigned)(s_speed_dkmh % 10u),
             (unsigned long)s_rpm_now, (unsigned long)s_vin_mv,
             s_oil_dc / 10, (s_oil_dc < 0 ? -s_oil_dc : s_oil_dc) % 10, (unsigned)s_oilt_status,
             (unsigned long)s_warn_bits, (unsigned long)s_faults,
             s_can_ok ? "ok" : "DOWN", (unsigned)s_can_st.tec, (unsigned)s_can_st.rec,
             (unsigned long)s_tx_drops, gauge_missing(now) ? "missing" : "ok");
}

/* ---- Public ---------------------------------------------------------------------------------- */

void app_main_init(void)
{
    uint32_t now = HAL_GetTick();

    port_log("\r\n==== cb750 brain fw %u.%u.%u ====\r\n",
             FW_VERSION_MAJOR, FW_VERSION_MINOR, FW_VERSION_PATCH);

    /* ADC1: calibrate, then scan continuously into s_adc by circular DMA. The DMA interrupts are
     * switched off afterwards: the buffer just stays current, at no CPU cost. */
    if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED) != HAL_OK ||
        HAL_ADC_Start_DMA(&hadc1, (uint32_t *)(void *)s_adc, ADC_N) != HAL_OK) {
        port_log("ADC: start failed\r\n");
    } else {
        __HAL_DMA_DISABLE_IT(hadc1.DMA_Handle, DMA_IT_TC | DMA_IT_HT);
    }

    /* Storage. */
    if (fram_init() != APP_OK) {
        s_faults |= FAULT_FRAM;
        port_log("FRAM: not found\r\n");
    }
    if (settings_load(&s_cfg) != APP_OK) {
        s_faults |= FAULT_SETTINGS;
    }
    if (spiflash_init() != APP_OK) {
        s_faults |= FAULT_FLASH;
        port_log("flash: not found\r\n");
    }

    /* Speed and RPM capture (TIM2 CH1/CH2, 1 us). */
    configure_speed_meter(true);
    configure_rpm_meter();
    if (HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1) != HAL_OK ||
        HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_2) != HAL_OK) {
        port_log("TIM2: start failed\r\n");
    }

    if (odo_init(pulse_meter_count(&s_spd)) != APP_OK || !odo_ok()) {
        s_faults |= FAULT_ODO;
    }
    reset_cause_t rc = reset_cause();
    fault_log_init(!(s_faults & FAULT_FRAM), rc, s_faults, odo_get()->odo_m / 1000u);
    port_log("boot %u, reset cause %u\r\n", (unsigned)fault_log_boot_count(), (unsigned)rc);

    /* Inputs. The EXTI lines are already live, so set up the turn state with interrupts off. */
    uint32_t irq = port_irq_save();
    turn_init(&s_turn_l, !pin_high(TURN_L_N_GPIO_Port, TURN_L_N_Pin), now);
    turn_init(&s_turn_r, !pin_high(TURN_R_N_GPIO_Port, TURN_R_N_Pin), now);
    port_irq_restore(irq);
    debounce_init(&s_neutral, DEBOUNCE_SAMPLES, pin_high(NEUTRAL_GPIO_Port, NEUTRAL_Pin));
    debounce_init(&s_oil_low, DEBOUNCE_SAMPLES, pin_high(OIL_LOW_GPIO_Port, OIL_LOW_Pin));
    debounce_init(&s_hibeam, DEBOUNCE_SAMPLES, !pin_high(HIBEAM_N_GPIO_Port, HIBEAM_N_Pin));
    lpf_init(&s_vin_lpf, VIN_LPF_SHIFT);
    lpf_init(&s_oilt_lpf, OILT_LPF_SHIFT);
    warnings_init(&s_warn);

    can_start();

    t_5 = t_10 = t_20 = t_50 = t_100 = t_500 = t_1000 = t_2000 = t_5000 = now;
    port_log("init done, faults 0x%02lx, odo %lu m\r\n",
             (unsigned long)s_faults, (unsigned long)odo_get()->odo_m);
}

void app_main_poll(void)
{
    uint32_t now = HAL_GetTick();

    /* CAN controller interrupt: service at once. */
    if (s_can_irq) {
        s_can_irq = false;
        can_service(now);
    }

    if (due(&t_5, 5u, now)) {
        job_inputs();
    }
    if (due(&t_10, 10u, now)) {
        job_analog();
        /* nINT stays low while frames are waiting; the EXTI is edge-only, so also check the level. */
        if (!pin_high(CAN_INT_GPIO_Port, CAN_INT_Pin)) {
            can_service(now);
        }
    }
    if (due(&t_20, 20u, now)) {
        job_speed_rpm();
    }

    bool send = false;
    if (due(&t_50, 50u, now)) {
        job_warnings(50u, now);
        if (ble_glue_ready()) {
            phone_task(now);
        }
        send = true;
    }
    /* Turn lamp edge: STATUS now, so the bar-end lamps flash in step. */
    uint8_t raw = turn_raw_now();
    if (s_status_now || raw != s_turn_raw) {
        s_status_now = false;
        send = true;
    }
    s_turn_raw = raw;
    if (send) {
        send_status(now);
    }

    if (due(&t_100, CAN_PERIOD_HB_MS, now)) {
        send_hb();
    }
    if (due(&t_500, CAN_PERIOD_ELECTRICAL_MS, now)) {
        send_electrical();
    }
    if (due(&t_1000, 1000u, now)) {
        if (!s_can_ok) {
            can_start();
        }
        send_engine_clock();
        send_odo_trip();
        send_settings();
        fault_log_update(s_faults, odo_get()->odo_m / 1000u);
    }
    if (due(&t_2000, CAN_PERIOD_MAINT_MS, now)) {
        send_maint(s_maint_next);
        s_maint_next = (uint8_t)((s_maint_next + 1u) % MAINT_ITEMS);
    }
    if (due(&t_5000, 5000u, now)) {
        job_log(now);
    }

    alert_pump();
    odo_task(now);
    job_led(now);
}

void app_set_time(uint8_t hour, uint8_t minute, uint8_t second)
{
    RTC_TimeTypeDef t = {0};
    t.Hours = hour;
    t.Minutes = minute;
    t.Seconds = second;
    t.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
    t.StoreOperation = RTC_STOREOPERATION_RESET;
    if (HAL_RTC_SetTime(&hrtc, &t, RTC_FORMAT_BIN) == HAL_OK) {
        s_clock_synced = true;
        send_engine_clock();   /* "1 Hz + on sync" */
    }
}

void app_set_phone_state(bool connected, bool bonded)
{
    s_phone_conn = connected;
    s_phone_bonded = bonded;
}

/* ---- HAL callbacks (ISR context) ------------------------------------------------------------- */

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance != TIM2) {
        return;
    }
    if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) {
        pulse_meter_edge(&s_spd, HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1));
    } else if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2) {
        pulse_meter_edge(&s_rpm, HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2));
    }
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    uint32_t now = HAL_GetTick();
    if (GPIO_Pin == TURN_L_N_Pin) {
        turn_edge(&s_turn_l, !pin_high(TURN_L_N_GPIO_Port, TURN_L_N_Pin), now);
        s_status_now = true;
    } else if (GPIO_Pin == TURN_R_N_Pin) {
        turn_edge(&s_turn_r, !pin_high(TURN_R_N_GPIO_Port, TURN_R_N_Pin), now);
        s_status_now = true;
    } else if (GPIO_Pin == CAN_INT_Pin) {
        s_can_irq = true;
    }
}

#endif /* !BRINGUP */
