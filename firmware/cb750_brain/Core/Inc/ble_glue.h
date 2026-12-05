/*
 * ble_glue.h - app/ble (phone.c, ancs.c, cts.c) on top of ST's STM32_WPAN BLE stack.
 *
 * ble_glue.c implements app/ble/ble_port.h with aci_gap_* / aci_gatt_* calls and forwards the stack's
 * events to phone_on_*(). The generated app_ble.c calls the functions below from its USER CODE
 * blocks (see the comments there). Everything runs in the ST sequencer / main-loop context.
 */
#ifndef BLE_GLUE_H
#define BLE_GLUE_H

#include <stdbool.h>
#include <stdint.h>

/* APP_BLE_Init(), end (USER CODE APP_BLE_Init_2): register the GATT event handler, start the phone
 * module and advertising. */
void ble_glue_init(void);

/* app_ble.c event hooks. */
void ble_glue_connected(uint16_t conn);
void ble_glue_disconnected(uint16_t conn, uint8_t reason);
void ble_glue_encryption_changed(uint16_t conn, uint8_t status, bool enabled);
void ble_glue_pairing_complete(uint16_t conn, uint8_t status, uint8_t reason);
void ble_glue_bond_lost(uint16_t conn);
void ble_glue_numeric_comparison(uint16_t conn);

/* True between ble_glue_init() and forever after (the stack is up). */
bool ble_glue_ready(void);

#endif /* BLE_GLUE_H */
