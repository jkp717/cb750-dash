/*
 * pulse_meter.h - period measurement from TIM2 input-capture timestamps (1 us tick, 32-bit).
 *
 * One instance for speed (TIM2_CH1, PA0) and one for RPM (TIM2_CH2, PA1).
 * The TIM2 capture ISR calls pulse_meter_edge() with the captured counter value.
 * Task code calls pulse_meter_period_us() / pulse_meter_count().
 *
 * Behaviour:
 *  - Edges closer than min_period_us to the last accepted edge are rejected (ringing / blanking).
 *  - The reported period is the average of the last few accepted periods.
 *  - If no edge has arrived for longer than the last period, the elapsed time is used instead,
 *    so the reading decays smoothly when slowing down.
 *  - After timeout_us with no edge, the period is 0 (= stopped).
 */
#ifndef APP_PULSE_METER_H
#define APP_PULSE_METER_H

#include <stdbool.h>
#include <stdint.h>

#define PULSE_METER_AVG 4u

typedef struct {
    /* config */
    uint32_t min_period_us;
    uint32_t timeout_us;
    /* state, written by ISR */
    volatile uint32_t last_edge_us;
    volatile uint32_t periods[PULSE_METER_AVG];
    volatile uint8_t n_periods;   /* valid entries in periods[], 0..PULSE_METER_AVG */
    volatile uint8_t idx;
    volatile bool have_edge;
    volatile uint32_t count;      /* accepted edges since init (wraps) */
} pulse_meter_t;

void pulse_meter_init(pulse_meter_t *pm, uint32_t min_period_us, uint32_t timeout_us);

/* ISR context. capture_us = TIM2 CCR value. */
void pulse_meter_edge(pulse_meter_t *pm, uint32_t capture_us);

/* Task context. now_us = current TIM2 counter (TIM2->CNT). Returns 0 when stopped. */
uint32_t pulse_meter_period_us(pulse_meter_t *pm, uint32_t now_us);

/* Task context. Total accepted edges (wraps at 2^32; use unsigned differences). */
uint32_t pulse_meter_count(const pulse_meter_t *pm);

/* Conversions. */
uint32_t rpm_from_period_us(uint32_t period_us, uint8_t pulses_per_rev);
/* Speed in mm/s from wheel pulse period. */
uint32_t speed_mm_s_from_period_us(uint32_t period_us, uint16_t circumference_mm, uint8_t pulses_per_rev);
/* mm/s to 0.1 mph and 0.1 km/h (rounded). */
uint16_t speed_mm_s_to_dmph(uint32_t mm_s);
uint16_t speed_mm_s_to_dkmh(uint32_t mm_s);

#endif /* APP_PULSE_METER_H */
