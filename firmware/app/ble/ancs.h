/*
 * ancs.h - Apple Notification Center Service client logic (protocol only, no BLE stack calls).
 *
 * The brain is the Notification Consumer. Flow:
 *   1. Notification Source (8-byte GATT notifications) reports added/modified/removed notifications.
 *   2. For the categories we care about, we write "Get Notification Attributes" to the Control Point.
 *   3. The reply arrives on the Data Source, possibly split over several GATT notifications.
 *
 * What is forwarded (HANDOFF.md section 10):
 *   - Incoming call  -> caller name (Title)
 *   - Missed call    -> caller name
 *   - Text from Messages (app id com.apple.MobileSMS) -> sender name (Title)
 *   - Incoming call removed (answered / declined / rang out) -> dismiss
 * Pre-existing notifications (sent in bulk right after subscribing) are ignored.
 *
 * One attribute request is outstanding at a time; others wait in a small queue.
 */
#ifndef APP_ANCS_H
#define APP_ANCS_H

#include <stdbool.h>
#include <stdint.h>

/* EventID */
enum { ANCS_EVT_ADDED = 0, ANCS_EVT_MODIFIED = 1, ANCS_EVT_REMOVED = 2 };
/* EventFlags */
#define ANCS_FLAG_SILENT        0x01u
#define ANCS_FLAG_IMPORTANT     0x02u
#define ANCS_FLAG_PRE_EXISTING  0x04u
#define ANCS_FLAG_POSITIVE_ACT  0x08u
#define ANCS_FLAG_NEGATIVE_ACT  0x10u
/* CategoryID */
enum {
    ANCS_CAT_OTHER = 0,
    ANCS_CAT_INCOMING_CALL = 1,
    ANCS_CAT_MISSED_CALL = 2,
    ANCS_CAT_VOICEMAIL = 3,
    ANCS_CAT_SOCIAL = 4,
    ANCS_CAT_SCHEDULE = 5,
    ANCS_CAT_EMAIL = 6,
};
/* Control Point CommandID */
enum { ANCS_CMD_GET_NOTIF_ATTRS = 0, ANCS_CMD_GET_APP_ATTRS = 1, ANCS_CMD_PERFORM_ACTION = 2 };
/* NotificationAttributeID */
enum { ANCS_ATTR_APP_ID = 0, ANCS_ATTR_TITLE = 1, ANCS_ATTR_SUBTITLE = 2, ANCS_ATTR_MESSAGE = 3 };
/* ActionID */
enum { ANCS_ACTION_POSITIVE = 0, ANCS_ACTION_NEGATIVE = 1 };

#define ANCS_TITLE_MAX   64u    /* requested max title length (bytes) */
#define ANCS_APPID_MAX   40u
#define ANCS_QUEUE       4u
#define ANCS_REPLY_TIMEOUT_MS 2000u

#define ANCS_APPID_MESSAGES "com.apple.MobileSMS"

typedef enum {
    ANCS_ALERT_INCOMING_CALL = 1,
    ANCS_ALERT_MISSED_CALL = 2,
    ANCS_ALERT_TEXT = 3,
} ancs_alert_kind_t;

typedef struct {
    /* Write bytes to the Control Point (GATT Write Request). Return true if the write was started.
     * The result must be reported later with ancs_on_cp_write_done(). */
    bool (*write_cp)(void *ctx, const uint8_t *data, uint16_t len);
    /* A complete alert with name (UTF-8, not NUL-terminated). */
    void (*on_alert)(void *ctx, ancs_alert_kind_t kind, const char *name, uint8_t name_len, uint32_t uid);
    /* The incoming call with this uid is gone (answered, declined or ended). */
    void (*on_call_dismissed)(void *ctx, uint32_t uid);
    void *ctx;
} ancs_cb_t;

typedef struct {
    uint32_t uid;
    uint8_t category;
} ancs_pending_t;

typedef struct {
    ancs_cb_t cb;

    /* request queue */
    ancs_pending_t queue[ANCS_QUEUE];
    uint8_t q_head, q_count;

    /* outstanding request */
    bool busy;            /* a request is written or a reply is being received */
    bool cp_write_pending;
    ancs_pending_t cur;
    uint8_t want_attrs;   /* attributes requested */
    uint32_t req_ms;

    /* Data Source parser */
    uint8_t ds_hdr[5];
    uint8_t ds_hdr_n;
    uint8_t ds_attr_hdr[3];
    uint8_t ds_attr_hdr_n;
    uint16_t ds_attr_left;
    uint8_t ds_attrs_done;
    uint8_t ds_attr_id;
    char title[ANCS_TITLE_MAX];
    uint8_t title_len;
    char app_id[ANCS_APPID_MAX];
    uint8_t app_id_len;

    /* current incoming call (for decline / dismiss) */
    bool call_active;
    uint32_t call_uid;
} ancs_t;

void ancs_init(ancs_t *a, const ancs_cb_t *cb);

/* Forget everything (call on disconnect / before subscribing). */
void ancs_reset(ancs_t *a);

/* GATT notification on the Notification Source characteristic. */
void ancs_on_notification_source(ancs_t *a, const uint8_t *data, uint16_t len, uint32_t now_ms);

/* GATT notification on the Data Source characteristic. */
void ancs_on_data_source(ancs_t *a, const uint8_t *data, uint16_t len, uint32_t now_ms);

/* Result of the last Control Point write (0 = success, else ATT error, e.g. 0xA2 invalid parameter). */
void ancs_on_cp_write_done(ancs_t *a, uint8_t att_status);

/* Call regularly: sends the next queued request and handles reply timeouts. */
void ancs_task(ancs_t *a, uint32_t now_ms);

/* Decline the current incoming call (Perform Notification Action, negative). Returns false if no call
 * is ringing or a request is outstanding (try again on the next task tick). */
bool ancs_decline_call(ancs_t *a);

/* Build a Get Notification Attributes command. Returns length. buf >= 12 bytes. */
uint16_t ancs_build_get_attrs(uint8_t *buf, uint32_t uid, bool with_app_id, uint16_t title_max);

#endif /* APP_ANCS_H */
