/* fake_ble.h */
#ifndef FAKE_BLE_H
#define FAKE_BLE_H

#include "../app/ble/ble_port.h"

typedef enum { FB_NONE = 0, FB_DISC_SVC, FB_DISC_CHARS, FB_DISC_DESC, FB_WRITE, FB_READ } fake_ble_op_t;

typedef struct {
    bool accept;            /* what ble_port_* GATT calls return */
    fake_ble_op_t last;
    unsigned ops;
    ble_uuid_t uuid;
    uint16_t start, end, handle, len;
    uint8_t data[32];
    unsigned adv_starts, security_requests, disconnects;
} fake_ble_t;

extern fake_ble_t g_ble;
void fake_ble_reset(void);

#endif
