/*
 * ble_port.h - the GATT-client operations app/ble needs from the BLE stack.
 *
 * Implemented in the CubeIDE project on top of ST's STM32_WPAN (aci_gap_* / aci_gatt_*), which
 * reports results through its event callbacks; the glue forwards those to the phone_on_*()
 * functions in phone.h. UUIDs are in canonical order (see ble_uuid.h).
 *
 * Only one GATT procedure runs at a time (phone.c guarantees that). Every ble_port_* call that
 * returns true must be followed later by exactly one phone_on_gatt_complete().
 */
#ifndef APP_BLE_PORT_H
#define APP_BLE_PORT_H

#include <stdbool.h>
#include <stdint.h>

#include "ble_uuid.h"

/* Connectable undirected advertising: device name, ANCS service solicitation (so iOS offers ANCS). */
bool ble_port_start_advertising(void);
void ble_port_stop_advertising(void);

/* Peripheral security request (pair/bond, or re-encrypt with stored bond). -> phone_on_encrypted() */
void ble_port_request_security(uint16_t conn);

/* Primary service discovery by UUID. -> phone_on_service_found()*, phone_on_gatt_complete() */
bool ble_port_discover_service(uint16_t conn, const ble_uuid_t *uuid);

/* All characteristics in [start, end]. -> phone_on_char_found()*, phone_on_gatt_complete() */
bool ble_port_discover_chars(uint16_t conn, uint16_t start, uint16_t end);

/* All descriptors in [start, end]. -> phone_on_descriptor_found()*, phone_on_gatt_complete() */
bool ble_port_discover_descriptors(uint16_t conn, uint16_t start, uint16_t end);

/* Write Request. -> phone_on_gatt_complete(att status) */
bool ble_port_write(uint16_t conn, uint16_t handle, const uint8_t *data, uint16_t len);

/* Read Request. -> phone_on_read_value(), phone_on_gatt_complete() */
bool ble_port_read(uint16_t conn, uint16_t handle);

void ble_port_disconnect(uint16_t conn);

#endif /* APP_BLE_PORT_H */
