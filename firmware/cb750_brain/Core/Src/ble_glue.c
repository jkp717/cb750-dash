/*
 * ble_glue.c - app/ble/ble_port.h on ST's STM32_WPAN BLE stack, and the stack events -> phone_on_*().
 *
 * Hand-written; CubeMX does not touch this file. See ble_glue.h.
 *
 * GATT client results arrive as vendor events in the 0x0Cxx group. ST's service controller hands
 * those to registered service handlers first; gatt_event() below claims the ones for our link.
 * Connection, security and GAP events stay in the generated SVCCTL_App_Notification(), whose USER
 * CODE blocks call the ble_glue_*() hooks.
 *
 * Advertising is owned here, not by the generated Adv_Request()/Adv_Cancel(): always fast
 * advertising while not connected, with the name and the ANCS service solicitation (iOS only offers
 * ANCS to a device that solicits it).
 */
#include "ble_glue.h"

#include <string.h>

#include "main.h"
#include "app_common.h"
#include "ble.h"
#include "tl.h"

#include "app_main.h"
#include "port.h"
#include "ble/ble_port.h"
#include "ble/phone.h"
#include "can/can_msgs.h"

#define ADV_NAME          "CB750"
#define DISCONNECT_REASON 0x13u   /* remote user terminated connection */
#define NO_CONN           0xFFFFu

static struct {
    bool ready;
    uint16_t conn;          /* NO_CONN when not connected */
    bool encrypted;
    bool gatt_busy;         /* a ble_port_* GATT procedure is running */
    uint8_t att_err;        /* last ATT error response during the procedure */
    ble_uuid_t disc_uuid;   /* UUID of the running service discovery */
} g = { .conn = NO_CONN };

/* ---- helpers --------------------------------------------------------------------------------- */

static uint16_t le16(const uint8_t *p)
{
    return (uint16_t)(p[0] | (p[1] << 8));
}

/* Stack UUIDs are little-endian byte arrays; app/ble uses canonical (string) order. */
static void uuid_from_le(ble_uuid_t *u, const uint8_t *p, uint8_t len)
{
    u->len = len;
    for (uint8_t i = 0; i < len; i++) {
        u->b[i] = p[len - 1u - i];
    }
}

static void uuid_to_stack(const ble_uuid_t *u, uint8_t *type, UUID_t *out)
{
    memset(out, 0, sizeof *out);
    if (u->len == 2u) {
        *type = UUID_TYPE_16;
        out->UUID_16 = (uint16_t)((u->b[0] << 8) | u->b[1]);
    } else {
        *type = UUID_TYPE_128;
        for (uint8_t i = 0; i < 16u; i++) {
            out->UUID_128[i] = u->b[15u - i];
        }
    }
}

static bool gatt_started(tBleStatus st, const char *what)
{
    if (st != BLE_STATUS_SUCCESS) {
        port_log("ble: %s refused (0x%02X)\r\n", what, st);
        return false;
    }
    g.gatt_busy = true;
    g.att_err = 0;
    return true;
}

/* ---- ble_port.h ------------------------------------------------------------------------------ */

bool ble_port_start_advertising(void)
{
    static const uint8_t name[] = { AD_TYPE_COMPLETE_LOCAL_NAME, 'C', 'B', '7', '5', '0' };
    uint8_t sol[2 + 16];

    /* Stop whatever is running (the generated code may have started its own advertising). */
    (void)aci_gap_set_non_discoverable();

    tBleStatus st = aci_gap_set_discoverable(ADV_IND,
                                             CFG_FAST_CONN_ADV_INTERVAL_MIN,
                                             CFG_FAST_CONN_ADV_INTERVAL_MAX,
                                             CFG_BLE_ADDRESS_TYPE,
                                             NO_WHITE_LIST_USE,
                                             sizeof name, name,
                                             0, NULL,
                                             0, 0);
    if (st != BLE_STATUS_SUCCESS) {
        port_log("ble: advertising start failed (0x%02X)\r\n", st);
        return false;
    }

    /* Flags (3) + name (7) + solicitation (18) = 28 of 31 bytes. */
    sol[0] = (uint8_t)(sizeof sol - 1u);
    sol[1] = AD_TYPE_SERV_SOLICIT_128_BIT_UUID_LIST;
    for (uint8_t i = 0; i < 16u; i++) {
        sol[2u + i] = BLE_UUID_ANCS_SERVICE.b[15u - i];
    }
    st = aci_gap_update_adv_data(sizeof sol, sol);
    if (st != BLE_STATUS_SUCCESS) {
        port_log("ble: ANCS solicitation not added (0x%02X)\r\n", st);
    }
    port_log("ble: advertising as " ADV_NAME "\r\n");
    return true;
}

void ble_port_stop_advertising(void)
{
    (void)aci_gap_set_non_discoverable();
}

void ble_port_request_security(uint16_t conn)
{
    tBleStatus st = aci_gap_peripheral_security_req(conn);
    if (st != BLE_STATUS_SUCCESS) {
        /* phone.c disconnects if encryption doesn't follow within its timeout. */
        port_log("ble: security request failed (0x%02X)\r\n", st);
    }
}

bool ble_port_discover_service(uint16_t conn, const ble_uuid_t *uuid)
{
    uint8_t type;
    UUID_t u;
    uuid_to_stack(uuid, &type, &u);
    g.disc_uuid = *uuid;
    return gatt_started(aci_gatt_disc_primary_service_by_uuid(conn, type, &u), "service discovery");
}

bool ble_port_discover_chars(uint16_t conn, uint16_t start, uint16_t end)
{
    return gatt_started(aci_gatt_disc_all_char_of_service(conn, start, end), "char discovery");
}

bool ble_port_discover_descriptors(uint16_t conn, uint16_t start, uint16_t end)
{
    return gatt_started(aci_gatt_disc_all_char_desc(conn, start, end), "descriptor discovery");
}

bool ble_port_write(uint16_t conn, uint16_t handle, const uint8_t *data, uint16_t len)
{
    if (len > 255u) {
        return false;
    }
    return gatt_started(aci_gatt_write_char_value(conn, handle, (uint8_t)len, data), "write");
}

bool ble_port_read(uint16_t conn, uint16_t handle)
{
    return gatt_started(aci_gatt_read_char_value(conn, handle), "read");
}

void ble_port_disconnect(uint16_t conn)
{
    (void)aci_gap_terminate(conn, DISCONNECT_REASON);
}

/* ---- GATT client events (registered as an ST service handler) -------------------------------- */

static void on_find_by_type_value(const aci_att_find_by_type_value_resp_event_rp0 *e)
{
    for (uint8_t i = 0; i < e->Num_of_Handle_Pair; i++) {
        phone_on_service_found(&g.disc_uuid, e->Attribute_Group_Handle_Pair[i].Found_Attribute_Handle,
                               e->Attribute_Group_Handle_Pair[i].Group_End_Handle);
    }
}

/* Characteristic declarations: [decl handle 2][properties 1][value handle 2][UUID 2 or 16]. */
static void on_read_by_type(const aci_att_read_by_type_resp_event_rp0 *e)
{
    uint8_t n = e->Handle_Value_Pair_Length;
    if (n != 7u && n != 21u) {
        return;
    }
    for (uint16_t off = 0; off + n <= e->Data_Length; off += n) {
        const uint8_t *p = &e->Handle_Value_Pair_Data[off];
        ble_uuid_t u;
        uuid_from_le(&u, p + 5, (uint8_t)(n - 5u));
        phone_on_char_found(&u, le16(p + 3), p[2]);
    }
}

/* Descriptors: [handle 2][UUID 2] (format 1) or [handle 2][UUID 16] (format 2). */
static void on_find_info(const aci_att_find_info_resp_event_rp0 *e)
{
    uint8_t ulen = (e->Format == 1u) ? 2u : 16u;
    uint8_t n = (uint8_t)(2u + ulen);
    for (uint16_t off = 0; off + n <= e->Event_Data_Length; off += n) {
        const uint8_t *p = &e->Handle_UUID_Pair[off];
        ble_uuid_t u;
        uuid_from_le(&u, p + 2, ulen);
        phone_on_descriptor_found(&u, le16(p));
    }
}

static void on_proc_complete(const aci_gatt_proc_complete_event_rp0 *e)
{
    if (!g.gatt_busy) {
        return;
    }
    g.gatt_busy = false;
    /* Discovery ends with an "attribute not found" error response but completes with success. */
    uint8_t status = 0;
    if (e->Error_Code != 0u) {
        status = (g.att_err != 0u) ? g.att_err : e->Error_Code;
    }
    phone_on_gatt_complete(status);
}

static SVCCTL_EvtAckStatus_t gatt_event(void *p_evt)
{
    hci_event_pckt *ev = (hci_event_pckt *)((hci_uart_pckt *)p_evt)->data;
    if (ev->evt != HCI_VENDOR_SPECIFIC_DEBUG_EVT_CODE || g.conn == NO_CONN) {
        return SVCCTL_EvtNotAck;
    }
    evt_blecore_aci *bc = (evt_blecore_aci *)ev->data;
    /* Every event below starts with the connection handle. */
    if (le16(bc->data) != g.conn) {
        return SVCCTL_EvtNotAck;
    }

    switch (bc->ecode) {
    case ACI_ATT_FIND_BY_TYPE_VALUE_RESP_VSEVT_CODE:
        on_find_by_type_value((const aci_att_find_by_type_value_resp_event_rp0 *)bc->data);
        break;
    case ACI_ATT_READ_BY_TYPE_RESP_VSEVT_CODE:
        on_read_by_type((const aci_att_read_by_type_resp_event_rp0 *)bc->data);
        break;
    case ACI_ATT_FIND_INFO_RESP_VSEVT_CODE:
        on_find_info((const aci_att_find_info_resp_event_rp0 *)bc->data);
        break;
    case ACI_ATT_READ_RESP_VSEVT_CODE: {
        const aci_att_read_resp_event_rp0 *e = (const aci_att_read_resp_event_rp0 *)bc->data;
        phone_on_read_value(e->Attribute_Value, e->Event_Data_Length);
        break;
    }
    case ACI_GATT_ERROR_RESP_VSEVT_CODE: {
        const aci_gatt_error_resp_event_rp0 *e = (const aci_gatt_error_resp_event_rp0 *)bc->data;
        g.att_err = e->Error_Code;
        break;
    }
    case ACI_GATT_PROC_COMPLETE_VSEVT_CODE:
        on_proc_complete((const aci_gatt_proc_complete_event_rp0 *)bc->data);
        break;
    case ACI_GATT_NOTIFICATION_VSEVT_CODE: {
        const aci_gatt_notification_event_rp0 *e = (const aci_gatt_notification_event_rp0 *)bc->data;
        phone_on_notification(e->Attribute_Handle, e->Attribute_Value, e->Attribute_Value_Length);
        break;
    }
    default:
        return SVCCTL_EvtNotAck;   /* e.g. indications: the generated code confirms them */
    }
    return SVCCTL_EvtAckFlowEnable;
}

/* ---- phone.c callbacks -> application -------------------------------------------------------- */

static void cb_alert(void *ctx, ancs_alert_kind_t kind, const char *name, uint8_t name_len)
{
    (void)ctx;
    uint8_t type = CAN_ALERT_OTHER;
    switch (kind) {
    case ANCS_ALERT_INCOMING_CALL: type = CAN_ALERT_INCOMING_CALL; break;
    case ANCS_ALERT_MISSED_CALL:   type = CAN_ALERT_MISSED_CALL; break;
    case ANCS_ALERT_TEXT:          type = CAN_ALERT_TEXT; break;
    default: break;
    }
    app_phone_alert(type, name, name_len);
}

static void cb_call_dismissed(void *ctx)
{
    (void)ctx;
    app_phone_alert(CAN_ALERT_DISMISS, "", 0);
}

static void cb_time(void *ctx, const cts_time_t *t)
{
    (void)ctx;
    app_set_time(t->hour, t->minute, t->second);
}

static void cb_link(void *ctx, bool connected, bool ancs_ready)
{
    (void)ctx;
    port_log("ble: link %s, ANCS %s\r\n", connected ? "up" : "down", ancs_ready ? "ready" : "no");
    app_set_phone_state(connected, connected && g.encrypted);
}

/* ---- hooks from app_ble.c -------------------------------------------------------------------- */

void ble_glue_init(void)
{
    static const phone_cb_t cb = {
        .on_alert = cb_alert,
        .on_call_dismissed = cb_call_dismissed,
        .on_time = cb_time,
        .on_link = cb_link,
        .ctx = NULL,
    };
    SVCCTL_RegisterSvcHandler(gatt_event);
    phone_init(&cb);
    g.ready = true;
    phone_start();   /* starts advertising */
}

bool ble_glue_ready(void)
{
    return g.ready;
}

void ble_glue_connected(uint16_t conn)
{
    port_log("ble: connected (0x%04X)\r\n", conn);
    g.conn = conn;
    g.encrypted = false;
    g.gatt_busy = false;
    phone_on_connected(conn);
}

void ble_glue_disconnected(uint16_t conn, uint8_t reason)
{
    if (conn != g.conn) {
        return;
    }
    g.conn = NO_CONN;
    g.encrypted = false;
    g.gatt_busy = false;
    phone_on_disconnected(reason);   /* restarts advertising */
}

void ble_glue_encryption_changed(uint16_t conn, uint8_t status, bool enabled)
{
    if (conn != g.conn) {
        return;
    }
    g.encrypted = (status == 0u) && enabled;
    phone_on_encrypted(g.encrypted);
}

void ble_glue_pairing_complete(uint16_t conn, uint8_t status, uint8_t reason)
{
    if (conn != g.conn) {
        return;
    }
    if (status != 0u) {
        port_log("ble: pairing failed (status %u, reason 0x%02X)\r\n", status, reason);
        phone_on_encrypted(false);
    } else {
        port_log("ble: paired\r\n");
    }
}

/* The phone forgot the pairing but we still hold its bond: allow it to pair again. */
void ble_glue_bond_lost(uint16_t conn)
{
    port_log("ble: bond lost, allowing re-pairing\r\n");
    (void)aci_gap_allow_rebond(conn);
}

/* Not expected with No Input/No Output, but never leave the phone waiting. */
void ble_glue_numeric_comparison(uint16_t conn)
{
    (void)aci_gap_numeric_comparison_value_confirm_yesno(conn, 1u);
}
