/* can_msgs.c - see can_msgs.h and docs/can_protocol.md */
#include "can_msgs.h"

#include <string.h>

/* ---- helpers ------------------------------------------------------------------------------ */
static void put16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void put24(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
}

static void put32(uint8_t *p, uint32_t v)
{
    put16(p, (uint16_t)v);
    put16(p + 2, (uint16_t)(v >> 16));
}

static uint16_t get16(const uint8_t *p)
{
    return (uint16_t)(p[0] | (p[1] << 8));
}

static uint32_t get24(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16);
}

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)get16(p) | ((uint32_t)get16(p + 2) << 16);
}

static void begin(can_msg_t *m, uint16_t id, uint8_t counter)
{
    m->id = id;
    m->dlc = 8;
    memset(m->data, 0, sizeof m->data);
    m->data[7] = (uint8_t)((counter & 0x0Fu) << 4);
}

static bool check(const can_msg_t *m, uint16_t id, uint8_t *counter)
{
    if (m->id != id || m->dlc != 8) {
        return false;
    }
    if (counter) {
        *counter = (uint8_t)(m->data[7] >> 4);
    }
    return true;
}

/* 10 m units, saturating at 24 bits. */
static uint32_t to_10m_u24(uint32_t m)
{
    uint32_t v = (m + 5u) / 10u;
    return v > 0xFFFFFFu ? 0xFFFFFFu : v;
}

/* ---- STATUS ------------------------------------------------------------------------------- */
void can_pack_status(can_msg_t *m, const can_status_t *v, uint8_t counter)
{
    begin(m, CAN_ID_STATUS, counter);
    put16(&m->data[0], v->warn_bits);
    m->data[2] = v->turn_raw;
    m->data[3] = v->sys_flags;
}

bool can_unpack_status(const can_msg_t *m, can_status_t *v, uint8_t *counter)
{
    if (!check(m, CAN_ID_STATUS, counter)) {
        return false;
    }
    v->warn_bits = get16(&m->data[0]);
    v->turn_raw = m->data[2];
    v->sys_flags = m->data[3];
    return true;
}

/* ---- SPEED_RPM ---------------------------------------------------------------------------- */
void can_pack_speed_rpm(can_msg_t *m, const can_speed_rpm_t *v, uint8_t counter)
{
    begin(m, CAN_ID_SPEED_RPM, counter);
    put16(&m->data[0], v->speed_dkmh);
    put16(&m->data[2], v->rpm);
    m->data[4] = v->flags;
}

bool can_unpack_speed_rpm(const can_msg_t *m, can_speed_rpm_t *v, uint8_t *counter)
{
    if (!check(m, CAN_ID_SPEED_RPM, counter)) {
        return false;
    }
    v->speed_dkmh = get16(&m->data[0]);
    v->rpm = get16(&m->data[2]);
    v->flags = m->data[4];
    return true;
}

/* ---- ELECTRICAL --------------------------------------------------------------------------- */
void can_pack_electrical(can_msg_t *m, const can_electrical_t *v, uint8_t counter)
{
    begin(m, CAN_ID_ELECTRICAL, counter);
    put16(&m->data[0], v->vin_mv);
    put16(&m->data[2], v->vdda_mv);
    put16(&m->data[4], v->aux_mv);
}

bool can_unpack_electrical(const can_msg_t *m, can_electrical_t *v, uint8_t *counter)
{
    if (!check(m, CAN_ID_ELECTRICAL, counter)) {
        return false;
    }
    v->vin_mv = get16(&m->data[0]);
    v->vdda_mv = get16(&m->data[2]);
    v->aux_mv = get16(&m->data[4]);
    return true;
}

/* ---- ENGINE_CLOCK ------------------------------------------------------------------------- */
void can_pack_engine_clock(can_msg_t *m, const can_engine_clock_t *v, uint8_t counter)
{
    begin(m, CAN_ID_ENGINE_CLOCK, counter);
    put16(&m->data[0], (uint16_t)v->oil_temp_dc);
    m->data[2] = v->oilt_status;
    m->data[3] = v->hour;
    m->data[4] = v->minute;
    m->data[5] = v->second;
}

bool can_unpack_engine_clock(const can_msg_t *m, can_engine_clock_t *v, uint8_t *counter)
{
    if (!check(m, CAN_ID_ENGINE_CLOCK, counter)) {
        return false;
    }
    v->oil_temp_dc = (int16_t)get16(&m->data[0]);
    v->oilt_status = m->data[2];
    v->hour = m->data[3];
    v->minute = m->data[4];
    v->second = m->data[5];
    return true;
}

/* ---- ODO / TRIP --------------------------------------------------------------------------- */
void can_pack_odo(can_msg_t *m, const can_odo_t *v, uint8_t counter)
{
    begin(m, CAN_ID_ODO, counter);
    put32(&m->data[0], v->odo_m);
}

bool can_unpack_odo(const can_msg_t *m, can_odo_t *v, uint8_t *counter)
{
    if (!check(m, CAN_ID_ODO, counter)) {
        return false;
    }
    v->odo_m = get32(&m->data[0]);
    return true;
}

void can_pack_trip(can_msg_t *m, const can_trip_t *v, uint8_t counter)
{
    begin(m, CAN_ID_TRIP, counter);
    put24(&m->data[0], to_10m_u24(v->trip_a_m));
    put24(&m->data[3], to_10m_u24(v->trip_b_m));
}

bool can_unpack_trip(const can_msg_t *m, can_trip_t *v, uint8_t *counter)
{
    if (!check(m, CAN_ID_TRIP, counter)) {
        return false;
    }
    v->trip_a_m = get24(&m->data[0]) * 10u;
    v->trip_b_m = get24(&m->data[3]) * 10u;
    return true;
}

/* ---- MAINT -------------------------------------------------------------------------------- */
void can_pack_maint(can_msg_t *m, const can_maint_t *v, uint8_t counter)
{
    begin(m, CAN_ID_MAINT, counter);
    m->data[0] = v->item;
    m->data[1] = v->state;
    put32(&m->data[2], (uint32_t)v->remaining_m);
}

bool can_unpack_maint(const can_msg_t *m, can_maint_t *v, uint8_t *counter)
{
    if (!check(m, CAN_ID_MAINT, counter)) {
        return false;
    }
    v->item = m->data[0];
    v->state = m->data[1];
    v->remaining_m = (int32_t)get32(&m->data[2]);
    return true;
}

/* ---- SETTINGS ----------------------------------------------------------------------------- */
void can_pack_settings(can_msg_t *m, const can_settings_t *v, uint8_t counter)
{
    begin(m, CAN_ID_SETTINGS, counter);
    m->data[0] = v->units;
    m->data[1] = v->clock_24h;
    m->data[2] = v->layout;
    put16(&m->data[3], (uint16_t)v->oil_hot_dc);
    m->data[6] = v->settings_seq;
}

bool can_unpack_settings(const can_msg_t *m, can_settings_t *v, uint8_t *counter)
{
    if (!check(m, CAN_ID_SETTINGS, counter)) {
        return false;
    }
    v->units = m->data[0];
    v->clock_24h = m->data[1];
    v->layout = m->data[2];
    v->oil_hot_dc = (int16_t)get16(&m->data[3]);
    v->settings_seq = m->data[6];
    return true;
}

/* ---- GAUGE_EVENT / SETTING_SET ------------------------------------------------------------ */
void can_pack_gauge_event(can_msg_t *m, const can_gauge_event_t *v, uint8_t counter)
{
    begin(m, CAN_ID_GAUGE_EVENT, counter);
    m->data[0] = v->event;
    m->data[1] = v->arg;
}

bool can_unpack_gauge_event(const can_msg_t *m, can_gauge_event_t *v, uint8_t *counter)
{
    if (!check(m, CAN_ID_GAUGE_EVENT, counter)) {
        return false;
    }
    v->event = m->data[0];
    v->arg = m->data[1];
    return true;
}

void can_pack_setting_set(can_msg_t *m, const can_setting_set_t *v, uint8_t counter)
{
    begin(m, CAN_ID_SETTING_SET, counter);
    m->data[0] = v->key;
    put32(&m->data[1], (uint32_t)v->value);
}

bool can_unpack_setting_set(const can_msg_t *m, can_setting_set_t *v, uint8_t *counter)
{
    if (!check(m, CAN_ID_SETTING_SET, counter)) {
        return false;
    }
    v->key = m->data[0];
    v->value = (int32_t)get32(&m->data[1]);
    return true;
}

/* ---- Heartbeats --------------------------------------------------------------------------- */
void can_pack_hb(can_msg_t *m, uint16_t id, const can_hb_t *v, uint8_t counter)
{
    begin(m, id, counter);
    m->data[0] = v->ver[0];
    m->data[1] = v->ver[1];
    m->data[2] = v->ver[2];
    m->data[3] = v->state;
    put16(&m->data[4], v->fault_bits);
    m->data[6] = v->extra;
}

bool can_unpack_hb(const can_msg_t *m, uint16_t id, can_hb_t *v, uint8_t *counter)
{
    if (!check(m, id, counter)) {
        return false;
    }
    v->ver[0] = m->data[0];
    v->ver[1] = m->data[1];
    v->ver[2] = m->data[2];
    v->state = m->data[3];
    v->fault_bits = get16(&m->data[4]);
    v->extra = m->data[6];
    return true;
}

/* ---- PHONE_ALERT -------------------------------------------------------------------------- */
#define ALERT_FIRST_TEXT 4u  /* text bytes in frame 0 */
#define ALERT_NEXT_TEXT  7u  /* text bytes in frames 1.. */

static uint8_t alert_frames_for(uint8_t len)
{
    if (len <= ALERT_FIRST_TEXT) {
        return 1;
    }
    return (uint8_t)(1u + (len - ALERT_FIRST_TEXT + ALERT_NEXT_TEXT - 1u) / ALERT_NEXT_TEXT);
}

/* Text range carried by frame idx. */
static void alert_span(uint8_t idx, uint8_t len, uint8_t *off, uint8_t *n)
{
    uint32_t o = (idx == 0) ? 0u : ALERT_FIRST_TEXT + (uint32_t)(idx - 1u) * ALERT_NEXT_TEXT;
    uint32_t cap = (idx == 0) ? ALERT_FIRST_TEXT : ALERT_NEXT_TEXT;
    uint32_t left = (o < len) ? (uint32_t)len - o : 0u;
    *off = (uint8_t)o;
    *n = (uint8_t)(left < cap ? left : cap);
}

void can_alert_tx_init(can_alert_tx_t *tx, uint8_t alert_id, uint8_t type, const char *text, size_t len)
{
    if (text == NULL) {
        len = 0;
    }
    if (len > CAN_ALERT_MAX_TEXT) {
        len = CAN_ALERT_MAX_TEXT;
        /* Don't cut a UTF-8 character in half: back up over continuation bytes. */
        while (len > 0 && ((uint8_t)text[len] & 0xC0u) == 0x80u) {
            len--;
        }
    }
    tx->alert_id = alert_id & 0x0Fu;
    tx->type = type;
    tx->len = (uint8_t)len;
    tx->n_frames = alert_frames_for(tx->len);
    tx->next = 0;
    if (len) {
        memcpy(tx->text, text, len);
    }
}

bool can_alert_tx_next(can_alert_tx_t *tx, can_msg_t *m)
{
    if (tx->next >= tx->n_frames) {
        return false;
    }
    uint8_t idx = tx->next++;
    m->id = CAN_ID_PHONE_ALERT;
    m->dlc = 8;
    memset(m->data, 0, sizeof m->data);
    m->data[0] = (uint8_t)((tx->alert_id << 4) | idx);

    uint8_t off, n;
    alert_span(idx, tx->len, &off, &n);
    if (idx == 0) {
        m->data[1] = tx->type;
        m->data[2] = tx->len;
        m->data[3] = tx->n_frames;
        memcpy(&m->data[4], tx->text + off, n);
    } else {
        memcpy(&m->data[1], tx->text + off, n);
    }
    return true;
}

void can_alert_rx_init(can_alert_rx_t *rx)
{
    memset(rx, 0, sizeof *rx);
}

bool can_alert_rx_feed(can_alert_rx_t *rx, const can_msg_t *m, uint32_t now_ms)
{
    if (m->id != CAN_ID_PHONE_ALERT || m->dlc != 8) {
        return false;
    }
    if (rx->active && (uint32_t)(now_ms - rx->start_ms) > CAN_ALERT_RX_TIMEOUT_MS) {
        rx->active = false;
    }
    uint8_t id = (uint8_t)(m->data[0] >> 4);
    uint8_t idx = (uint8_t)(m->data[0] & 0x0Fu);

    if (idx == 0) {
        uint8_t len = m->data[2];
        uint8_t n_frames = m->data[3];
        if (len > CAN_ALERT_MAX_TEXT || n_frames != alert_frames_for(len)) {
            rx->active = false;
            return false;
        }
        rx->active = true;
        rx->alert_id = id;
        rx->type = m->data[1];
        rx->len = len;
        rx->n_frames = n_frames;
        rx->got_mask = 0;
        rx->start_ms = now_ms;
    } else if (!rx->active || id != rx->alert_id || idx >= rx->n_frames) {
        return false;
    }

    uint8_t off, n;
    alert_span(idx, rx->len, &off, &n);
    memcpy(rx->text + off, &m->data[idx == 0 ? 4 : 1], n);
    rx->got_mask |= (uint16_t)(1u << idx);

    if (rx->got_mask == (uint16_t)((1u << rx->n_frames) - 1u)) {
        rx->text[rx->len] = '\0';
        rx->active = false;
        return true;
    }
    return false;
}
