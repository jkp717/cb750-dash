/* fake_bringup_hw.c - bringup_hw.h on the PC. Tests set g_bu to steer the checks. */
#include "fake_bringup_hw.h"

#include <string.h>

#include "fake_port.h"

fake_bu_t g_bu;

void fake_bu_reset(void)
{
    memset(&g_bu, 0, sizeof g_bu);
    g_bu.hse = g_bu.lse = true;
    g_bu.lse_millihz = 32768000u;
    g_bu.adc_ok = true;
    /* 3.3 V VDDA: VREFINT_CAL taken at 3.6 V, so raw = cal * 3.6 / 3.3. */
    g_bu.adc.vrefint_cal = 1517;
    g_bu.adc.vrefint = 1655;
    g_bu.adc.vin = 2840;      /* about 12.6 V through 100k/22k */
    g_bu.adc.oilt = 4095;     /* sensor unplugged */
    g_bu.adc.aux = 0;
    g_bu.pins = BU_PIN_HIBEAM_N | BU_PIN_TURN_L_N | BU_PIN_TURN_R_N | BU_PIN_CAN_INT_N;
    g_bu.ble_state = BU_BLE_ADVERTISING;
}

void bu_hw_led(bool on)
{
    if (on != g_bu.led) {
        g_bu.led_changes++;
    }
    g_bu.led = on;
}

bool bu_hw_hse_ready(void) { return g_bu.hse; }
bool bu_hw_lse_ready(void) { return g_bu.lse; }
uint32_t bu_hw_lse_millihz(void) { return g_bu.lse_millihz; }

bool bu_hw_adc_read(bu_adc_t *out)
{
    *out = g_bu.adc;
    return g_bu.adc_ok;
}

/* CAN_INT_N follows the emulated FIFO2 "not empty" flag when loopback emulation is on. */
uint8_t bu_hw_pins(void)
{
    uint8_t p = g_bu.pins;
    if (g_mcp_loopback && (g_mcp[0x06C] & 0x01u) && g_bu.int_wired) {
        p = (uint8_t)(p & ~BU_PIN_CAN_INT_N);
    }
    return p;
}

uint32_t bu_hw_now_us(void) { return g_bu.now_us; }

bu_ble_state_t bu_hw_ble_state(void)
{
    g_bu.ble_polls++;
    return g_bu.ble_state;
}
