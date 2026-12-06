/* pulse_meter.c */
#include "pulse_meter.h"

#include "../port.h"

static uint8_t clamp_avg(uint8_t n, uint8_t max)
{
    if (n < 1u) {
        return 1u;
    }
    return n > max ? max : n;
}

/* Caller holds the IRQ lock. */
static void clear_periods(pulse_meter_t *pm)
{
    for (unsigned i = 0; i < pm->cap; i++) {
        pm->periods[i] = 0;
    }
    pm->sum = 0;
    pm->newest = 0;
    pm->n_periods = 0;
    pm->idx = 0;
}

void pulse_meter_init(pulse_meter_t *pm, volatile uint32_t *buf, uint8_t cap,
                      uint32_t min_period_us, uint32_t timeout_us, uint8_t n_avg)
{
    uint32_t s = port_irq_save();
    pm->periods = buf;
    pm->cap = clamp_avg(cap, (uint8_t)PULSE_METER_MAX_AVG);
    pm->last_edge_us = 0;
    pm->have_edge = false;
    pm->count = 0;
    port_irq_restore(s);
    pulse_meter_configure(pm, min_period_us, timeout_us, n_avg);
}

void pulse_meter_configure(pulse_meter_t *pm, uint32_t min_period_us, uint32_t timeout_us, uint8_t n_avg)
{
    uint32_t s = port_irq_save();
    pm->min_period_us = min_period_us;
    pm->timeout_us = timeout_us;
    pm->n_avg = clamp_avg(n_avg, pm->cap);
    clear_periods(pm);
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
        pm->sum = 0;
        pm->n_periods = 0;
        pm->idx = 0;
        return;
    }
    uint8_t i = pm->idx;
    if (pm->n_periods >= pm->n_avg) {
        pm->sum -= pm->periods[i]; /* the oldest entry is overwritten */
    } else {
        pm->n_periods++;
    }
    pm->periods[i] = dt;
    pm->sum += dt;
    pm->newest = dt;
    pm->idx = (uint8_t)((i + 1u) % pm->n_avg);
}

uint32_t pulse_meter_period_us(pulse_meter_t *pm, uint32_t now_us)
{
    uint32_t s = port_irq_save();
    bool have = pm->have_edge;
    uint32_t last = pm->last_edge_us;
    uint8_t n = pm->n_periods;
    uint64_t sum = pm->sum;
    uint32_t newest = pm->newest;
    port_irq_restore(s);

    if (!have) {
        return 0;
    }
    uint32_t since = now_us - last;
    if (since > pm->timeout_us) {
        /* Forget the old periods so a 32-bit counter wrap (~71 min) can't revive them. */
        s = port_irq_save();
        if (pm->last_edge_us == last) {
            pm->sum = 0;
            pm->n_periods = 0;
            pm->idx = 0;
            pm->have_edge = false; /* next edge starts a fresh measurement */
        }
        port_irq_restore(s);
        return 0;
    }
    if (n == 0) {
        return 0; /* only one edge so far */
    }

    uint32_t avg = (uint32_t)(sum / n);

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

speed_meter_cfg_t speed_meter_cfg(uint16_t circumference_mm, uint8_t magnets)
{
    uint8_t m = clamp_avg(magnets, (uint8_t)PULSE_METER_MAX_AVG);
    /* Pulse spacing along the road = circumference / magnets; period = spacing / speed. */
    uint64_t num = (uint64_t)circumference_mm * 1000000ull;
    speed_meter_cfg_t c;
    c.min_period_us = (uint32_t)(num / ((uint64_t)m * SPEED_BLANK_MM_S));
    c.timeout_us = (uint32_t)(num / ((uint64_t)m * SPEED_MIN_MM_S));
    c.n_avg = m;
    return c;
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
