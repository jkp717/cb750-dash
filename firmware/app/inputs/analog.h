/*
 * analog.h - conversions for the ADC1 channels (12-bit, VREF+ = VDDA = 3V3 rail).
 *
 *   IN4  PA9  VIN_SENSE   100k/22k divider from VIN_RP
 *   IN8  PA3  OILT_SENSE  AEM 30-2012 NTC to ground, 1k pull-up to 3V3 (ratiometric)
 *   IN7  PA2  AUX_IO      spare
 *   IN13      VREFINT     used to measure the real VDDA
 */
#ifndef APP_ANALOG_H
#define APP_ANALOG_H

#include <stdbool.h>
#include <stdint.h>

#define ADC_FULL_SCALE 4095u

/* VREFINT factory calibration: raw reading at VDDA = 3.6 V (DS13258 table 11, address 0x1FFF75AA). */
#define VREFINT_CAL_VDDA_MV 3600u

/* Real VDDA in mV from the VREFINT reading and its factory calibration word. 0 if invalid. */
uint32_t analog_vdda_mv(uint16_t vrefint_raw, uint16_t vrefint_cal);

/* Raw ADC code to pin voltage in mV. */
uint32_t analog_raw_to_mv(uint16_t raw, uint32_t vdda_mv);

/* Supply voltage (VIN_RP) in mV from the VIN_SENSE reading. */
uint32_t analog_vin_mv(uint16_t raw, uint32_t vdda_mv);

typedef enum {
    OILT_OK = 0,
    OILT_OPEN,   /* sensor unplugged / wire broken (reads near full scale) */
    OILT_SHORT,  /* wire shorted to ground (reads near zero) */
} oilt_status_t;

/*
 * Oil temperature in 0.1 degC from the OILT_SENSE reading. Ratiometric (pull-up and VREF+
 * are both 3V3), so no VDDA correction is needed. *status reports open/short.
 */
int16_t analog_oil_temp_dc(uint16_t raw, oilt_status_t *status);

/* Sensor resistance in ohms (exposed for the Garage page / calibration). UINT32_MAX if open. */
uint32_t analog_oil_ntc_ohms(uint16_t raw);

/* Simple first-order low-pass for display values: y += (x - y) / 2^shift. Keep y scaled by 2^shift. */
typedef struct {
    uint8_t shift;
    bool primed;
    int32_t acc; /* value << shift */
} lpf_t;

void lpf_init(lpf_t *f, uint8_t shift);
int32_t lpf_update(lpf_t *f, int32_t x);

#endif /* APP_ANALOG_H */
