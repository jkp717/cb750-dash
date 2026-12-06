/*
 * pulse_meter.h - period measurement from TIM2 input-capture timestamps (1 us tick, 32-bit).
 *
 * One instance for speed (TIM2_CH1, PA0) and one for RPM (TIM2_CH2, PA1). Each instance uses a
 * caller-owned period buffer sized for its own averaging depth, e.g.
 *   static volatile uint32_t s_rpm_buf[PULSE_METER_RPM_AVG];
 * The TIM2 capture ISR calls pulse_meter_edge() with the captured counter value.
 * Task code calls pulse_meter_period_us() / pulse_meter_count().
 *
 * Behaviour:
 *  - Edges closer than min_period_us to the last accepted edge are rejected (ringing / blanking).
 *  - The reported period is the average of the last n_avg accepted periods (fewer right after a
 *    start). For speed, n_avg = magnets per wheel rev, so the average spans exactly one wheel turn
 *    and uneven magnet spacing cancels out.
 *  - If no edge has arrived for longer than the last period, the elapsed time is used instead,
 *    so the reading decays smoothly when slowing down.
 *  - After timeout_us with no edge, the period is 0 (= stopped).
 */
#ifndef APP_PULSE_METER_H
#define APP_PULSE_METER_H

#include <stdbool.h>
#include <stdint.h>

#define PULSE_METER_MAX_AVG 64u   /* = settings speed_ppr upper limit */
#define PULSE_METER_RPM_AVG 4u

typedef struct {
    /* config */
    uint32_t min_period_us;
    uint32_t timeout_us;
    volatile uint32_t *periods;   /* caller's buffer, cap entries */
    uint8_t cap;                  /* buffer size, 1..PULSE_METER_MAX_AVG */
    uint8_t n_avg;                /* 1..cap */
    /* state, written by ISR */
    volatile uint32_t last_edge_us;
    volatile uint64_t sum;        /* sum of the n_periods valid entries */
    volatile uint32_t newest;     /* most recent period */
    volatile uint8_t n_periods;   /* valid entries in periods[], 0..n_avg */
    volatile uint8_t idx;
    volatile bool have_edge;
    volatile uint32_t count;      /* accepted edges since init (wraps) */
} pulse_meter_t;

/* buf holds cap periods (cap clamped to 1..PULSE_METER_MAX_AVG). n_avg is clamped to 1..cap. */
void pulse_meter_init(pulse_meter_t *pm, volatile uint32_t *buf, uint8_t cap,
                      uint32_t min_period_us, uint32_t timeout_us, uint8_t n_avg);

/* Change the configuration at run time (e.g. after a settings change). The edge count is kept, so
 * the odometer doesn't lose or gain distance; the period average restarts. n_avg is clamped to 1..cap. */
void pulse_meter_configure(pulse_meter_t *pm, uint32_t min_period_us, uint32_t timeout_us, uint8_t n_avg);

/* ISR context. capture_us = TIM2 CCR value. */
void pulse_meter_edge(pulse_meter_t *pm, uint32_t capture_us);

/* Task context. now_us = current TIM2 counter (TIM2->CNT). Returns 0 when stopped. */
uint32_t pulse_meter_period_us(pulse_meter_t *pm, uint32_t now_us);

/* Task context. Total accepted edges (wraps at 2^32; use unsigned differences). */
uint32_t pulse_meter_count(const pulse_meter_t *pm);

/*
 * Speed-sensor configuration from tyre circumference and magnets per wheel rev.
 *  - Blanking: the pulse period at SPEED_BLANK_MM_S (well above any real speed).
 *  - Timeout: the pulse period at SPEED_MIN_MM_S; slower reads as 0.
 *  - Averaging: one wheel turn (n_avg = magnets).
 */
#define SPEED_BLANK_MM_S 111111u  /* 400 km/h */
#define SPEED_MIN_MM_S     1341u  /* 3 mph */
typedef struct { uint32_t min_period_us, timeout_us; uint8_t n_avg; } speed_meter_cfg_t;
speed_meter_cfg_t speed_meter_cfg(uint16_t circumference_mm, uint8_t magnets);

/* Conversions. */
uint32_t rpm_from_period_us(uint32_t period_us, uint8_t pulses_per_rev);
/* Speed in mm/s from wheel pulse period. */
uint32_t speed_mm_s_from_period_us(uint32_t period_us, uint16_t circumference_mm, uint8_t pulses_per_rev);
/* mm/s to 0.1 mph and 0.1 km/h (rounded). */
uint16_t speed_mm_s_to_dmph(uint32_t mm_s);
uint16_t speed_mm_s_to_dkmh(uint32_t mm_s);

#endif /* APP_PULSE_METER_H */
