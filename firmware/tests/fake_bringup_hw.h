/* fake_bringup_hw.h */
#ifndef FAKE_BRINGUP_HW_H
#define FAKE_BRINGUP_HW_H

#include "../bringup/bringup_hw.h"

typedef struct {
    bool led;
    unsigned led_changes;
    bool hse, lse;
    uint32_t lse_millihz;
    bool adc_ok;
    bu_adc_t adc;
    uint8_t pins;
    bool int_wired;        /* nINT follows the emulated RX FIFO (false = broken PA12 trace) */
    uint32_t now_us;
    bu_ble_state_t ble_state;
    unsigned ble_polls;
} fake_bu_t;

extern fake_bu_t g_bu;
void fake_bu_reset(void);

#endif
