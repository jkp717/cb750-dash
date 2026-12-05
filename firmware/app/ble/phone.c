/* phone.c - see phone.h */
#include "phone.h"

#include <string.h>

#include "../port.h"
#include "ble_port.h"

#define SECURITY_TIMEOUT_MS 30000u  /* rider may need to accept the pairing prompt */
#define GATT_ERR_START      0xFFu   /* local: the stack refused to start the procedure */

static const uint8_t k_cccd_notify[2] = { 0x01, 0x00 };

static struct {
    phone_cb_t cb;
    phone_state_t st;
    bool started;
    bool connected;
    uint16_t conn;
    uint32_t now;
    uint32_t state_ms;

    bool gatt_busy;
    bool gatt_for_ancs;
    uint32_t gatt_ms;

    bool svc_found;
    uint16_t svc_start, svc_end;

    uint16_t ns_val, ns_cccd, ds_val, ds_cccd, cp_val;
    bool ancs_ready;

    uint16_t ct_val, ct_cccd;
    uint8_t ct_props;

    ancs_t ancs;
} s;

static void enter(phone_state_t st);

/* ---- ANCS callbacks ----------------------------------------------------------------------- */
static bool ancs_write_cp(void *ctx, const uint8_t *data, uint16_t len)
{
    (void)ctx;
    if (s.st != PHONE_READY || s.gatt_busy || s.cp_val == 0) {
        return false;
    }
    if (!ble_port_write(s.conn, s.cp_val, data, len)) {
        return false;
    }
    s.gatt_busy = true;
    s.gatt_for_ancs = true;
    s.gatt_ms = s.now;
    return true;
}

static void ancs_alert(void *ctx, ancs_alert_kind_t kind, const char *name, uint8_t len, uint32_t uid)
{
    (void)ctx;
    (void)uid;
    if (s.cb.on_alert) {
        s.cb.on_alert(s.cb.ctx, kind, name, len);
    }
}

static void ancs_dismissed(void *ctx, uint32_t uid)
{
    (void)ctx;
    (void)uid;
    if (s.cb.on_call_dismissed) {
        s.cb.on_call_dismissed(s.cb.ctx);
    }
}

/* ---- helpers ------------------------------------------------------------------------------ */
static void link_changed(void)
{
    if (s.cb.on_link) {
        s.cb.on_link(s.cb.ctx, s.connected, s.ancs_ready);
    }
}

static void clear_link(void)
{
    s.gatt_busy = false;
    s.gatt_for_ancs = false;
    s.svc_found = false;
    s.ns_val = s.ns_cccd = s.ds_val = s.ds_cccd = s.cp_val = 0;
    s.ct_val = s.ct_cccd = 0;
    s.ct_props = 0;
    s.ancs_ready = false;
    ancs_reset(&s.ancs);
}

/* Start a GATT procedure for the state machine. If the stack refuses, behave as if it failed. */
static void gatt_start(bool started)
{
    if (started) {
        s.gatt_busy = true;
        s.gatt_for_ancs = false;
        s.gatt_ms = s.now;
    } else {
        phone_on_gatt_complete(GATT_ERR_START);
    }
}

void phone_init(const phone_cb_t *cb)
{
    memset(&s, 0, sizeof s);
    s.cb = *cb;
    ancs_cb_t acb = {
        .write_cp = ancs_write_cp,
        .on_alert = ancs_alert,
        .on_call_dismissed = ancs_dismissed,
        .ctx = NULL,
    };
    ancs_init(&s.ancs, &acb);
}

void phone_start(void)
{
    s.started = true;
    if (!s.connected) {
        s.st = PHONE_ADVERTISING;
        (void)ble_port_start_advertising();
    }
}

phone_state_t phone_state(void) { return s.st; }
bool phone_connected(void) { return s.connected; }
bool phone_ancs_ready(void) { return s.ancs_ready; }
bool phone_decline_call(void) { return s.ancs_ready && ancs_decline_call(&s.ancs); }

/* ---- state machine ------------------------------------------------------------------------ */
static void enter(phone_state_t st)
{
    s.st = st;
    s.state_ms = s.now;
    switch (st) {
    case PHONE_ANCS_SVC:
        s.svc_found = false;
        gatt_start(ble_port_discover_service(s.conn, &BLE_UUID_ANCS_SERVICE));
        break;
    case PHONE_ANCS_CHARS:
        gatt_start(ble_port_discover_chars(s.conn, s.svc_start, s.svc_end));
        break;
    case PHONE_ANCS_DESC:
        gatt_start(ble_port_discover_descriptors(s.conn, s.svc_start, s.svc_end));
        break;
    case PHONE_ANCS_SUB_DS:
        gatt_start(ble_port_write(s.conn, s.ds_cccd, k_cccd_notify, 2));
        break;
    case PHONE_ANCS_SUB_NS:
        gatt_start(ble_port_write(s.conn, s.ns_cccd, k_cccd_notify, 2));
        break;
    case PHONE_CTS_SVC: {
        static const ble_uuid_t cts = BLE_UUID16(BLE_UUID16_CTS_SERVICE);
        s.svc_found = false;
        gatt_start(ble_port_discover_service(s.conn, &cts));
        break;
    }
    case PHONE_CTS_CHARS:
        gatt_start(ble_port_discover_chars(s.conn, s.svc_start, s.svc_end));
        break;
    case PHONE_CTS_DESC:
        gatt_start(ble_port_discover_descriptors(s.conn, s.svc_start, s.svc_end));
        break;
    case PHONE_CTS_READ:
        gatt_start(ble_port_read(s.conn, s.ct_val));
        break;
    case PHONE_CTS_SUB:
        gatt_start(ble_port_write(s.conn, s.ct_cccd, k_cccd_notify, 2));
        break;
    case PHONE_READY:
        port_log("phone: ready (ancs %u, cts %u)\r\n", s.ancs_ready, s.ct_val != 0);
        link_changed();
        break;
    default:
        break;
    }
}

/* Decide the next state after the current GATT procedure finished. */
static void advance(uint8_t status)
{
    bool ok = (status == 0);
    switch (s.st) {
    case PHONE_ANCS_SVC:
        enter(ok && s.svc_found ? PHONE_ANCS_CHARS : PHONE_CTS_SVC);
        break;
    case PHONE_ANCS_CHARS:
        enter(ok && s.ns_val && s.ds_val && s.cp_val ? PHONE_ANCS_DESC : PHONE_CTS_SVC);
        break;
    case PHONE_ANCS_DESC:
        enter(ok && s.ns_cccd && s.ds_cccd ? PHONE_ANCS_SUB_DS : PHONE_CTS_SVC);
        break;
    case PHONE_ANCS_SUB_DS:
        enter(ok ? PHONE_ANCS_SUB_NS : PHONE_CTS_SVC);
        break;
    case PHONE_ANCS_SUB_NS:
        if (ok) {
            s.ancs_ready = true;
        } else {
            port_log("phone: ANCS subscribe failed %02X\r\n", status);
        }
        enter(PHONE_CTS_SVC);
        break;
    case PHONE_CTS_SVC:
        enter(ok && s.svc_found ? PHONE_CTS_CHARS : PHONE_READY);
        break;
    case PHONE_CTS_CHARS:
        if (!ok || s.ct_val == 0) {
            enter(PHONE_READY);
        } else {
            enter((s.ct_props & BLE_PROP_NOTIFY) ? PHONE_CTS_DESC : PHONE_CTS_READ);
        }
        break;
    case PHONE_CTS_DESC:
        enter(PHONE_CTS_READ);
        break;
    case PHONE_CTS_READ:
        enter(s.ct_cccd ? PHONE_CTS_SUB : PHONE_READY);
        break;
    case PHONE_CTS_SUB:
        enter(PHONE_READY);
        break;
    default:
        break;
    }
}

void phone_task(uint32_t now_ms)
{
    s.now = now_ms;
    if (!s.connected) {
        return;
    }
    if (s.gatt_busy && (uint32_t)(now_ms - s.gatt_ms) > PHONE_GATT_TIMEOUT_MS) {
        port_log("phone: GATT timeout in state %u, disconnecting\r\n", s.st);
        ble_port_disconnect(s.conn);
        return;
    }
    if (s.st == PHONE_SECURING && (uint32_t)(now_ms - s.state_ms) > SECURITY_TIMEOUT_MS) {
        port_log("phone: no encryption, disconnecting\r\n");
        ble_port_disconnect(s.conn);
        return;
    }
    if (s.st == PHONE_READY && s.ancs_ready) {
        ancs_task(&s.ancs, now_ms);
    }
}

/* ---- events ------------------------------------------------------------------------------- */
void phone_on_connected(uint16_t conn)
{
    clear_link();
    s.connected = true;
    s.conn = conn;
    s.st = PHONE_SECURING;
    s.state_ms = s.now;
    link_changed();
    ble_port_request_security(conn);
}

void phone_on_disconnected(uint8_t reason)
{
    port_log("phone: disconnected (0x%02X)\r\n", reason);
    clear_link();
    s.connected = false;
    link_changed();
    s.st = PHONE_OFF;
    if (s.started) {
        s.st = PHONE_ADVERTISING;
        (void)ble_port_start_advertising();
    }
}

void phone_on_encrypted(bool ok)
{
    if (s.st != PHONE_SECURING) {
        return; /* re-encryption later in the connection: nothing to do */
    }
    if (!ok) {
        port_log("phone: pairing/encryption failed\r\n");
        ble_port_disconnect(s.conn);
        return;
    }
    enter(PHONE_ANCS_SVC);
}

void phone_on_service_found(const ble_uuid_t *uuid, uint16_t start, uint16_t end)
{
    (void)uuid; /* discovery was by UUID */
    if (!s.svc_found) {
        s.svc_found = true;
        s.svc_start = start;
        s.svc_end = end;
    }
}

void phone_on_char_found(const ble_uuid_t *uuid, uint16_t value_handle, uint8_t properties)
{
    if (s.st == PHONE_ANCS_CHARS) {
        if (ble_uuid_eq(uuid, &BLE_UUID_ANCS_NOTIF_SOURCE)) {
            s.ns_val = value_handle;
        } else if (ble_uuid_eq(uuid, &BLE_UUID_ANCS_DATA_SOURCE)) {
            s.ds_val = value_handle;
        } else if (ble_uuid_eq(uuid, &BLE_UUID_ANCS_CONTROL_POINT)) {
            s.cp_val = value_handle;
        }
    } else if (s.st == PHONE_CTS_CHARS) {
        if (ble_uuid_is16(uuid, BLE_UUID16_CURRENT_TIME)) {
            s.ct_val = value_handle;
            s.ct_props = properties;
        }
    }
}

/* A CCCD belongs to the characteristic with the highest value handle below it. */
static uint16_t owner_of(uint16_t h, const uint16_t *vals, unsigned n)
{
    uint16_t best = 0;
    for (unsigned i = 0; i < n; i++) {
        if (vals[i] && vals[i] < h && vals[i] > best) {
            best = vals[i];
        }
    }
    return best;
}

void phone_on_descriptor_found(const ble_uuid_t *uuid, uint16_t handle)
{
    if (!ble_uuid_is16(uuid, BLE_UUID16_CCCD)) {
        return;
    }
    if (s.st == PHONE_ANCS_DESC) {
        const uint16_t vals[3] = { s.ns_val, s.ds_val, s.cp_val };
        uint16_t o = owner_of(handle, vals, 3);
        if (o && o == s.ns_val) {
            s.ns_cccd = handle;
        } else if (o && o == s.ds_val) {
            s.ds_cccd = handle;
        }
    } else if (s.st == PHONE_CTS_DESC) {
        const uint16_t vals[1] = { s.ct_val };
        if (owner_of(handle, vals, 1) == s.ct_val && s.ct_cccd == 0) {
            s.ct_cccd = handle;
        }
    }
}

static void got_time(const uint8_t *data, uint16_t len)
{
    cts_time_t t;
    if (cts_parse_current_time(data, len, &t)) {
        if (s.cb.on_time) {
            s.cb.on_time(s.cb.ctx, &t);
        }
    } else {
        port_log("phone: bad CTS value\r\n");
    }
}

void phone_on_read_value(const uint8_t *data, uint16_t len)
{
    if (s.st == PHONE_CTS_READ) {
        got_time(data, len);
    }
}

void phone_on_gatt_complete(uint8_t att_status)
{
    if (s.gatt_for_ancs) {
        s.gatt_busy = false;
        s.gatt_for_ancs = false;
        ancs_on_cp_write_done(&s.ancs, att_status);
        return;
    }
    s.gatt_busy = false;
    if (!s.connected) {
        return;
    }
    advance(att_status);
}

void phone_on_notification(uint16_t handle, const uint8_t *data, uint16_t len)
{
    if (handle == 0) {
        return;
    }
    if (handle == s.ns_val) {
        ancs_on_notification_source(&s.ancs, data, len, s.now);
    } else if (handle == s.ds_val) {
        ancs_on_data_source(&s.ancs, data, len, s.now);
    } else if (handle == s.ct_val) {
        got_time(data, len);
    }
}
