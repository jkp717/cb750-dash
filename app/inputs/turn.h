/*
 * turn.h - turn signal tracking (PA8 TURN_L_N, PB7 TURN_R_N; low = lamp lit).
 *
 * The EXTI ISR calls turn_edge() with the new lamp state; the caller should also queue a CAN
 * Status frame right away so the gauge's bar-end lamps flash in step.
 * "active" stays true for TURN_HOLD_MS after the lamp last went out, so a flashing signal reads
 * as continuously on for the indicator/warning logic.
 */
#ifndef APP_TURN_H
#define APP_TURN_H

#include <stdbool.h>
#include <stdint.h>

#define TURN_HOLD_MS 1000u

typedef enum { TURN_LEFT = 0, TURN_RIGHT = 1 } turn_side_t;

typedef struct {
    volatile bool lit;           /* raw lamp state now */
    volatile uint32_t last_lit_ms; /* last time the lamp was seen lit */
    volatile bool seen;
} turn_t;

void turn_init(turn_t *t, bool lit_now, uint32_t now_ms);

/* ISR or task: lamp state changed. lit = !pin_level. */
void turn_edge(turn_t *t, bool lit, uint32_t now_ms);

bool turn_lit(const turn_t *t);
bool turn_active(const turn_t *t, uint32_t now_ms);

#endif /* APP_TURN_H */
