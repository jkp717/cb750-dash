/*
 * ble_uuid.h - UUID type for app/ble.
 *
 * Convention: all UUIDs in app/ble are stored in CANONICAL order (the order of the printed string,
 * most significant byte first). The ST glue converts to/from the stack's little-endian arrays.
 */
#ifndef APP_BLE_UUID_H
#define APP_BLE_UUID_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    uint8_t len;      /* 2 or 16 */
    uint8_t b[16];    /* canonical order; for 16-bit UUIDs only b[0..1] are used (b[0] = high byte) */
} ble_uuid_t;

#define BLE_UUID16(v) { 2, { (uint8_t)((v) >> 8), (uint8_t)(v) } }

static inline bool ble_uuid_eq(const ble_uuid_t *a, const ble_uuid_t *b)
{
    return a->len == b->len && memcmp(a->b, b->b, a->len) == 0;
}

static inline bool ble_uuid_is16(const ble_uuid_t *a, uint16_t v)
{
    return a->len == 2 && a->b[0] == (uint8_t)(v >> 8) && a->b[1] == (uint8_t)v;
}

/* Apple Notification Center Service (ANCS) */
extern const ble_uuid_t BLE_UUID_ANCS_SERVICE;        /* 7905F431-B5CE-4E99-A40F-4B1E122D00D0 */
extern const ble_uuid_t BLE_UUID_ANCS_NOTIF_SOURCE;   /* 9FBF120D-6301-42D9-8C58-25E699A21DBD */
extern const ble_uuid_t BLE_UUID_ANCS_CONTROL_POINT;  /* 69D1D8F3-45E1-49A8-9821-9BBDFDAAD9D9 */
extern const ble_uuid_t BLE_UUID_ANCS_DATA_SOURCE;    /* 22EAC6E9-24D6-4BB5-BE44-B36ACE7C7BFB */

/* Current Time Service */
#define BLE_UUID16_CTS_SERVICE       0x1805u
#define BLE_UUID16_CURRENT_TIME      0x2A2Bu
#define BLE_UUID16_LOCAL_TIME_INFO   0x2A0Fu
/* Descriptors */
#define BLE_UUID16_CCCD              0x2902u

#endif /* APP_BLE_UUID_H */
