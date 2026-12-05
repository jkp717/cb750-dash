/*
 * can_msgs.h - brain <-> gauge CAN IDs and frame packing (docs/can_protocol.md).
 *
 * Shared by the brain and (later) the gauge firmware. Classic CAN 2.0, 11-bit IDs, 8-byte frames,
 * little-endian fields. Byte 7 bits 7..4 = rolling counter on every frame except PHONE_ALERT.
 * Firmware-update frames (0x140-0x142, CAN-FD) are not defined here yet.
 */
#ifndef APP_CAN_MSGS_H
#define APP_CAN_MSGS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* ---- IDs ---------------------------------------------------------------------------------- */
#define CAN_ID_STATUS        0x100u  /* B->G 20 Hz + on change */
#define CAN_ID_SPEED_RPM     0x101u  /* B->G 50 Hz */
#define CAN_ID_ELECTRICAL    0x102u  /* B->G 2 Hz */
#define CAN_ID_ENGINE_CLOCK  0x103u  /* B->G 1 Hz + on sync */
#define CAN_ID_ODO           0x104u  /* B->G 1 Hz */
#define CAN_ID_TRIP          0x105u  /* B->G 1 Hz */
#define CAN_ID_MAINT         0x106u  /* B->G per item */
#define CAN_ID_SETTINGS      0x107u  /* B->G 1 Hz + on change */
#define CAN_ID_PHONE_ALERT   0x110u  /* B->G segmented, on event */
#define CAN_ID_GAUGE_EVENT   0x120u  /* G->B on event */
#define CAN_ID_SETTING_SET   0x121u  /* G->B on event */
#define CAN_ID_BRAIN_HB      0x130u  /* B->G 10 Hz */
#define CAN_ID_GAUGE_HB      0x131u  /* G->B 10 Hz */
#define CAN_ID_FW_CTRL       0x140u  /* B->G CAN-FD (later) */
#define CAN_ID_FW_DATA       0x141u  /* B->G CAN-FD (later) */
#define CAN_ID_FW_ACK        0x142u  /* G->B CAN-FD (later) */

/* ---- Rates / timeouts --------------------------------------------------------------------- */
#define CAN_PERIOD_STATUS_MS       50u
#define CAN_PERIOD_SPEED_RPM_MS    20u
#define CAN_PERIOD_ELECTRICAL_MS   500u
#define CAN_PERIOD_ENGINE_CLOCK_MS 1000u
#define CAN_PERIOD_ODO_MS          1000u
#define CAN_PERIOD_TRIP_MS         1000u
#define CAN_PERIOD_MAINT_MS        2000u   /* one item per period, round-robin */
#define CAN_PERIOD_SETTINGS_MS     1000u
#define CAN_PERIOD_HB_MS           100u
#define CAN_TIMEOUT_MS             500u    /* NO DATA / gauge missing */

/* ---- Generic classic frame ---------------------------------------------------------------- */
typedef struct {
    uint16_t id;
    uint8_t dlc;
    uint8_t data[8];
} can_msg_t;

/* ---- Field values ------------------------------------------------------------------------- */
/* STATUS.turn_raw */
#define CAN_TURN_L_LIT 0x01u
#define CAN_TURN_R_LIT 0x02u
/* STATUS.sys_flags */
#define CAN_SYS_CLOCK_SYNCED   0x01u
#define CAN_SYS_PHONE_CONN     0x02u
#define CAN_SYS_PHONE_BONDED   0x04u
#define CAN_SYS_FRAM_FAULT     0x08u
#define CAN_SYS_FLASH_FAULT    0x10u
#define CAN_SYS_GAUGE_MISSING  0x20u
#define CAN_SYS_OTA            0x40u
/* SPEED_RPM.flags */
#define CAN_SR_SPEED_VALID 0x01u
#define CAN_SR_RPM_VALID   0x02u
#define CAN_SR_LOCKOUT     0x04u
/* ENGINE_CLOCK.hour when the clock is not synced */
#define CAN_HOUR_NOT_SYNCED 0xFFu
/* MAINT.state */
enum { CAN_MAINT_DISABLED = 0, CAN_MAINT_OK = 1, CAN_MAINT_DUE_SOON = 2, CAN_MAINT_OVERDUE = 3 };
/* PHONE_ALERT.type */
enum {
    CAN_ALERT_INCOMING_CALL = 1,
    CAN_ALERT_MISSED_CALL = 2,
    CAN_ALERT_TEXT = 3,
    CAN_ALERT_DISMISS = 4,
    CAN_ALERT_OTHER = 5,
};
/* GAUGE_EVENT.event */
enum {
    CAN_EV_A_SHORT = 1,
    CAN_EV_A_LONG = 2,
    CAN_EV_B_SHORT = 3,
    CAN_EV_B_LONG = 4,
    CAN_EV_AB = 5,
    CAN_EV_RESET_TRIP = 10,
    CAN_EV_RESET_MAINT = 11,
    CAN_EV_DECLINE_CALL = 12,
    CAN_EV_DISMISS_ALERT = 13,
};
/* SETTING_SET.key */
enum {
    CAN_SET_UNITS = 1,
    CAN_SET_CLOCK_24H = 2,
    CAN_SET_LAYOUT = 3,
    CAN_SET_TYRE_CIRC_MM = 4,
    CAN_SET_OIL_HOT_DC = 5,
    CAN_SET_LOCKOUT_DKMH = 6,
    CAN_SET_ODO_KM = 7,
    CAN_SET_SPEED_MAGNETS = 8, /* speed sensor magnets per wheel rev, 1..64 */
    CAN_SET_MAINT0_KM = 10, /* 10..13 = maintenance item 0..3 interval */
};
/* HB.state */
enum { CAN_HB_BOOT = 0, CAN_HB_RUN = 1, CAN_HB_OTA = 2, CAN_HB_FAULT = 3 };

/* ---- Decoded frames ----------------------------------------------------------------------- */
typedef struct { uint16_t warn_bits; uint8_t turn_raw; uint8_t sys_flags; } can_status_t;
typedef struct { uint16_t speed_dkmh; uint16_t rpm; uint8_t flags; } can_speed_rpm_t;
typedef struct { uint16_t vin_mv; uint16_t vdda_mv; uint16_t aux_mv; } can_electrical_t;
typedef struct { int16_t oil_temp_dc; uint8_t oilt_status; uint8_t hour, minute, second; } can_engine_clock_t;
typedef struct { uint32_t odo_m; } can_odo_t;
typedef struct { uint32_t trip_a_m; uint32_t trip_b_m; } can_trip_t; /* sent in 10 m units, 24-bit */
typedef struct { uint8_t item; uint8_t state; int32_t remaining_m; } can_maint_t;
typedef struct { uint8_t units; uint8_t clock_24h; uint8_t layout; int16_t oil_hot_dc; uint8_t settings_seq; } can_settings_t;
typedef struct { uint8_t event; uint8_t arg; } can_gauge_event_t;
typedef struct { uint8_t key; int32_t value; } can_setting_set_t;
typedef struct { uint8_t ver[3]; uint8_t state; uint16_t fault_bits; uint8_t extra; } can_hb_t;

/*
 * pack: fills id, dlc = 8, data (counter in byte 7 bits 7..4; only the low 4 bits of counter are used).
 * unpack: returns false if id or dlc is wrong. counter may be NULL.
 */
void can_pack_status(can_msg_t *m, const can_status_t *v, uint8_t counter);
bool can_unpack_status(const can_msg_t *m, can_status_t *v, uint8_t *counter);
void can_pack_speed_rpm(can_msg_t *m, const can_speed_rpm_t *v, uint8_t counter);
bool can_unpack_speed_rpm(const can_msg_t *m, can_speed_rpm_t *v, uint8_t *counter);
void can_pack_electrical(can_msg_t *m, const can_electrical_t *v, uint8_t counter);
bool can_unpack_electrical(const can_msg_t *m, can_electrical_t *v, uint8_t *counter);
void can_pack_engine_clock(can_msg_t *m, const can_engine_clock_t *v, uint8_t counter);
bool can_unpack_engine_clock(const can_msg_t *m, can_engine_clock_t *v, uint8_t *counter);
void can_pack_odo(can_msg_t *m, const can_odo_t *v, uint8_t counter);
bool can_unpack_odo(const can_msg_t *m, can_odo_t *v, uint8_t *counter);
void can_pack_trip(can_msg_t *m, const can_trip_t *v, uint8_t counter);
bool can_unpack_trip(const can_msg_t *m, can_trip_t *v, uint8_t *counter);
void can_pack_maint(can_msg_t *m, const can_maint_t *v, uint8_t counter);
bool can_unpack_maint(const can_msg_t *m, can_maint_t *v, uint8_t *counter);
void can_pack_settings(can_msg_t *m, const can_settings_t *v, uint8_t counter);
bool can_unpack_settings(const can_msg_t *m, can_settings_t *v, uint8_t *counter);
void can_pack_gauge_event(can_msg_t *m, const can_gauge_event_t *v, uint8_t counter);
bool can_unpack_gauge_event(const can_msg_t *m, can_gauge_event_t *v, uint8_t *counter);
void can_pack_setting_set(can_msg_t *m, const can_setting_set_t *v, uint8_t counter);
bool can_unpack_setting_set(const can_msg_t *m, can_setting_set_t *v, uint8_t *counter);
/* id = CAN_ID_BRAIN_HB or CAN_ID_GAUGE_HB */
void can_pack_hb(can_msg_t *m, uint16_t id, const can_hb_t *v, uint8_t counter);
bool can_unpack_hb(const can_msg_t *m, uint16_t id, can_hb_t *v, uint8_t *counter);

/* ---- PHONE_ALERT segmentation ------------------------------------------------------------- */
#define CAN_ALERT_MAX_TEXT   88u
#define CAN_ALERT_MAX_FRAMES 13u
#define CAN_ALERT_RX_TIMEOUT_MS 200u

typedef struct {
    uint8_t alert_id;  /* 0..15 */
    uint8_t type;
    uint8_t len;
    uint8_t n_frames;
    uint8_t next;      /* next frame index to send */
    char text[CAN_ALERT_MAX_TEXT];
} can_alert_tx_t;

/*
 * Prepare an alert. text is UTF-8, truncated to CAN_ALERT_MAX_TEXT bytes on a character boundary.
 * Then call can_alert_tx_next() until it returns false.
 */
void can_alert_tx_init(can_alert_tx_t *tx, uint8_t alert_id, uint8_t type, const char *text, size_t len);
bool can_alert_tx_next(can_alert_tx_t *tx, can_msg_t *m);

typedef struct {
    bool active;
    uint8_t alert_id;
    uint8_t type;
    uint8_t len;
    uint8_t n_frames;
    uint16_t got_mask;   /* bit per frame received */
    uint32_t start_ms;
    char text[CAN_ALERT_MAX_TEXT + 1]; /* NUL-terminated when complete */
} can_alert_rx_t;

void can_alert_rx_init(can_alert_rx_t *rx);
/* Feed a PHONE_ALERT frame. Returns true when an alert is complete (type/len/text valid in rx). */
bool can_alert_rx_feed(can_alert_rx_t *rx, const can_msg_t *m, uint32_t now_ms);

#endif /* APP_CAN_MSGS_H */
