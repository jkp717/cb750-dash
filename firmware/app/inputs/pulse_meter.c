/* pulse_meter.c */
#include "pulse_meter.h"

#include "../port.h"

void pulse_meter_init(pulse_meter_t *pm, uint32_t min_period_us, uint32_t timeout_us)
{
    uint32_t s = port_irq_save();
    pm->min_period_us = min_period_us;
    pm->timeout_us = timeout_us;
    pm->last_edge_us = 0;
    for (unsigned i = 0; i < PULSE_METER_AVG; i++) {
        pm->periods[i] = 0;
    }
    pm->n_periods = 0;
    pm->idx = 0;
    pm->have_edge = false;
    pm->count = 0;
    port_irq_restore(s);
}

void pulse_meter_edge(pulse_meter_t *pm, uint32_t capture_us)
{
    if (!pm->have_edge) {
        pm->have_edge = true;
        pm->last_edge_us = capture_us;
        pm->count++;
        return;
    }
    uint32_t dt = capture_us - pm->last_edge_us;
    if (dt < pm->min_period_us) {
        return; /* ringing / bounce: ignore, keep the original edge time */
    }
    pm->last_edge_us = capture_us;
    pm->count++;
    if (dt > pm->timeout_us) {
        /* First edge after a stop: start a new measurement, no valid period yet. */
        pm->n_periods = 0;
        return;
    }
    pm->periods[pm->idx] = dt;
    pm->idx = (uint8_t)((pm->idx + 1u) % PULSE_METER_AVG);
    if (pm->n_periods < PULSE_METER_AVG) {
        pm->n_periods++;
    }
}

uint32_t pulse_meter_period_us(pulse_meter_t *pm, uint32_t now_us)
{
    uint32_t s = port_irq_save();
    bool have = pm->have_edge;
    uint32_t last = pm->last_edge_us;
    uint8_t n = pm->n_periods;
    uint8_t idx = pm->idx;
    uint32_t p[PULSE_METER_AVG];
    for (unsigned i = 0; i < PULSE_METER_AVG; i++) {
        p[i] = pm->periods[i];
    }
    port_irq_restore(s);

    if (!have || n == 0) {
        return 0;
    }
    uint32_t since = now_us - last;
    if (since > pm->timeout_us) {
        /* Forget the old periods so a 32-bit counter wrap (~71 min) can't revive them. */
        s = port_irq_save();
        if (pm->last_edge_us == last) {
            pm->n_periods = 0;
            pm->have_edge = false; /* next edge starts a fresh measurement */
        }
        port_irq_restore(s);
        return 0;
    }

    uint64_t sum = 0;
    for (unsigned i = 0; i < n; i++) {
        sum += p[(idx + PULSE_METER_AVG - 1u - i) % PULSE_METER_AVG];
    }
    uint32_t avg = (uint32_t)(sum / n);
    uint32_t newest = p[(idx + PULSE_METER_AVG - 1u) % PULSE_METER_AVG];

    /* Slowing down with no new edge yet: the true period is at least 'since'. */
    if (since > newest && since > avg) {
        return since;
    }
    return avg;
}

uint32_t pulse_meter_count(const pulse_meter_t *pm)
{
    return pm->count; /* single aligned 32-bit read is atomic on Cortex-M */
}

uint32_t rpm_from_period_us(uint32_t period_us, uint8_t pulses_per_rev)
{
    if (period_us == 0 || pulses_per_rev == 0) {
        return 0;
    }
    return (uint32_t)((60000000ull + ((uint64_t)period_us * pulses_per_rev) / 2u) /
                      ((uint64_t)period_us * pulses_per_rev));
}

uint32_t speed_mm_s_from_period_us(uint32_t period_us, uint16_t circumference_mm, uint8_t pulses_per_rev)
{
    if (period_us == 0 || pulses_per_rev == 0) {
        return 0;
    }
    uint64_t den = (uint64_t)period_us * pulses_per_rev;
    return (uint32_t)(((uint64_t)circumference_mm * 1000000ull + den / 2u) / den);
}

/* 1 mph = 447.04 mm/s, so 0.1 mph = 44.704 mm/s. */
uint16_t speed_mm_s_to_dmph(uint32_t mm_s)
{
    uint64_t v = ((uint64_t)mm_s * 1000u + 22352u) / 44704u;
    return (uint16_t)(v > 0xFFFFu ? 0xFFFFu : v);
}

/* 0.1 km/h = 27.777 mm/s -> dkmh = mm_s * 36 / 1000. */
uint16_t speed_mm_s_to_dkmh(uint32_t mm_s)
{
    uint64_t v = ((uint64_t)mm_s * 36u + 500u) / 1000u;
    return (uint16_t)(v > 0xFFFFu ? 0xFFFFu : v);
}
