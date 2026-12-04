/* analog.c */
#include "analog.h"

#include <math.h>
#include <stddef.h>

#define OILT_PULLUP_OHMS 1000u
#define OILT_OPEN_OHMS   200000u  /* above this: open circuit */
#define OILT_SHORT_OHMS  50u      /* below this: short (150 degC is still ~189 ohm) */

/* VIN divider: 100k over 22k. */
#define VIN_DIV_NUM 122u
#define VIN_DIV_DEN 22u

/*
 * AEM 30-2012 points from HANDOFF.md section 9 (degC, ohms).
 * Interpolated as a straight line in (ln R, 1/T), which is exact for a Beta-model NTC between points.
 * Outside the table the end segments are extended.
 * TODO: add the full AEM table (cold end especially) for better accuracy below 60 degC.
 */
typedef struct {
    float temp_c;
    float ohms;
} ntc_point_t;

static const ntc_point_t k_aem_30_2012[] = {
    { 60.0f, 2676.0f },
    { 80.0f, 1331.0f },
    { 100.0f, 710.0f },
    { 120.0f, 403.0f },
    { 150.0f, 189.0f },
};
#define N_POINTS (sizeof k_aem_30_2012 / sizeof k_aem_30_2012[0])

uint32_t analog_vdda_mv(uint16_t vrefint_raw, uint16_t vrefint_cal)
{
    if (vrefint_raw == 0 || vrefint_cal == 0) {
        return 0;
    }
    return (VREFINT_CAL_VDDA_MV * (uint32_t)vrefint_cal + vrefint_raw / 2u) / vrefint_raw;
}

uint32_t analog_raw_to_mv(uint16_t raw, uint32_t vdda_mv)
{
    return ((uint32_t)raw * vdda_mv + ADC_FULL_SCALE / 2u) / ADC_FULL_SCALE;
}

uint32_t analog_vin_mv(uint16_t raw, uint32_t vdda_mv)
{
    uint64_t num = (uint64_t)raw * vdda_mv * VIN_DIV_NUM;
    uint64_t den = (uint64_t)ADC_FULL_SCALE * VIN_DIV_DEN;
    return (uint32_t)((num + den / 2u) / den);
}

uint32_t analog_oil_ntc_ohms(uint16_t raw)
{
    if (raw >= ADC_FULL_SCALE) {
        return UINT32_MAX;
    }
    /* V/Vref = R / (R + Rpu)  ->  R = Rpu * raw / (FS - raw) */
    return (uint32_t)(((uint64_t)OILT_PULLUP_OHMS * raw + (ADC_FULL_SCALE - raw) / 2u) /
                      (ADC_FULL_SCALE - raw));
}

static float interp_temp_c(float ohms)
{
    /* Table is ordered by rising temperature = falling resistance. Pick the segment. */
    size_t i = 0;
    while (i + 2 < N_POINTS && ohms < k_aem_30_2012[i + 1].ohms) {
        i++;
    }
    const ntc_point_t *a = &k_aem_30_2012[i];
    const ntc_point_t *b = &k_aem_30_2012[i + 1];
    float inv_ta = 1.0f / (a->temp_c + 273.15f);
    float inv_tb = 1.0f / (b->temp_c + 273.15f);
    float la = logf(a->ohms);
    float lb = logf(b->ohms);
    float inv_t = inv_ta + (logf(ohms) - la) * (inv_tb - inv_ta) / (lb - la);
    return 1.0f / inv_t - 273.15f;
}

int16_t analog_oil_temp_dc(uint16_t raw, oilt_status_t *status)
{
    uint32_t ohms = analog_oil_ntc_ohms(raw);
    oilt_status_t st = OILT_OK;
    if (ohms > OILT_OPEN_OHMS) {
        st = OILT_OPEN;
    } else if (ohms < OILT_SHORT_OHMS) {
        st = OILT_SHORT;
    }
    if (status) {
        *status = st;
    }
    if (st != OILT_OK) {
        return 0;
    }
    float t = interp_temp_c((float)ohms);
    if (t > 300.0f) {
        t = 300.0f;
    } else if (t < -50.0f) {
        t = -50.0f;
    }
    return (int16_t)lroundf(t * 10.0f);
}

void lpf_init(lpf_t *f, uint8_t shift)
{
    f->shift = shift;
    f->primed = false;
    f->acc = 0;
}

int32_t lpf_update(lpf_t *f, int32_t x)
{
    if (!f->primed) {
        f->acc = x * (1 << f->shift);
        f->primed = true;
    } else {
        f->acc += x - (f->acc >> f->shift);
    }
    return f->acc >> f->shift;
}
