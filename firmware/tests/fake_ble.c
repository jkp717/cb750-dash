/* fake_ble.c - records ble_port_* calls so tests can script a phone session. */
#include "fake_ble.h"

#include <string.h>

fake_ble_t g_ble;

void fake_ble_reset(void)
{
    memset(&g_ble, 0, sizeof g_ble);
    g_ble.accept = true;
}

static bool op(fake_ble_op_t o)
{
    g_ble.last = o;
    g_ble.ops++;
    return g_ble.accept;
}

bool ble_port_start_advertising(void)
{
    g_ble.adv_starts++;
    return true;
}

void ble_port_stop_advertising(void) {}

void ble_port_request_security(uint16_t conn)
{
    (void)conn;
    g_ble.security_requests++;
}

bool ble_port_discover_service(uint16_t conn, const ble_uuid_t *uuid)
{
    (void)conn;
    g_ble.uuid = *uuid;
    return op(FB_DISC_SVC);
}

bool ble_port_discover_chars(uint16_t conn, uint16_t start, uint16_t end)
{
    (void)conn;
    g_ble.start = start;
    g_ble.end = end;
    return op(FB_DISC_CHARS);
}

bool ble_port_discover_descriptors(uint16_t conn, uint16_t start, uint16_t end)
{
    (void)conn;
    g_ble.start = start;
    g_ble.end = end;
    return op(FB_DISC_DESC);
}

bool ble_port_write(uint16_t conn, uint16_t handle, const uint8_t *data, uint16_t len)
{
    (void)conn;
    g_ble.handle = handle;
    g_ble.len = len < sizeof g_ble.data ? len : (uint16_t)sizeof g_ble.data;
    memcpy(g_ble.data, data, g_ble.len);
    return op(FB_WRITE);
}

bool ble_port_read(uint16_t conn, uint16_t handle)
{
    (void)conn;
    g_ble.handle = handle;
    return op(FB_READ);
}

void ble_port_disconnect(uint16_t conn)
{
    (void)conn;
    g_ble.disconnects++;
}
