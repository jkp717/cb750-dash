/*
 * phone.h - iPhone link: advertising, security, GATT discovery of ANCS + CTS, subscriptions,
 * time sync, and routing of notifications. Stack-independent; talks to the stack via ble_port.h.
 *
 * Sequence after connection:
 *   request security -> (encrypted) -> discover ANCS service/chars/descriptors
 *   -> subscribe Data Source, then Notification Source (Apple's recommended order)
 *   -> discover CTS -> read Current Time -> subscribe Current Time (if notifiable) -> READY
 * A missing service is skipped, not fatal (e.g. ANCS appears only once the phone has bonded).
 */
#ifndef APP_PHONE_H
#define APP_PHONE_H

#include <stdbool.h>
#include <stdint.h>

#include "ancs.h"
#include "ble_uuid.h"
#include "cts.h"

typedef enum {
    PHONE_OFF = 0,
    PHONE_ADVERTISING,
    PHONE_SECURING,
    PHONE_ANCS_SVC,
    PHONE_ANCS_CHARS,
    PHONE_ANCS_DESC,
    PHONE_ANCS_SUB_DS,
    PHONE_ANCS_SUB_NS,
    PHONE_CTS_SVC,
    PHONE_CTS_CHARS,
    PHONE_CTS_DESC,
    PHONE_CTS_READ,
    PHONE_CTS_SUB,
    PHONE_READY,
} phone_state_t;

typedef struct {
    void (*on_alert)(void *ctx, ancs_alert_kind_t kind, const char *name, uint8_t name_len);
    void (*on_call_dismissed)(void *ctx);
    void (*on_time)(void *ctx, const cts_time_t *t);
    void (*on_link)(void *ctx, bool connected, bool ancs_ready);
    void *ctx;
} phone_cb_t;

#define PHONE_GATT_TIMEOUT_MS 5000u

void phone_init(const phone_cb_t *cb);
void phone_start(void);                 /* begin advertising (call at key-on after BLE stack is up) */
void phone_task(uint32_t now_ms);       /* call regularly (e.g. every 50 ms) */

phone_state_t phone_state(void);
bool phone_connected(void);
bool phone_ancs_ready(void);
bool phone_decline_call(void);

/* ---- events from the ST glue -------------------------------------------------------------- */
void phone_on_connected(uint16_t conn);
void phone_on_disconnected(uint8_t reason);
void phone_on_encrypted(bool ok);
void phone_on_service_found(const ble_uuid_t *uuid, uint16_t start, uint16_t end);
void phone_on_char_found(const ble_uuid_t *uuid, uint16_t value_handle, uint8_t properties);
void phone_on_descriptor_found(const ble_uuid_t *uuid, uint16_t handle);
void phone_on_read_value(const uint8_t *data, uint16_t len);
void phone_on_gatt_complete(uint8_t att_status);
void phone_on_notification(uint16_t handle, const uint8_t *data, uint16_t len);

/* GATT characteristic property bits */
#define BLE_PROP_NOTIFY 0x10u

#endif /* APP_PHONE_H */
