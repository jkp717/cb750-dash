/* turn.c */
#include "turn.h"

#include "../port.h"

void turn_init(turn_t *t, bool lit_now, uint32_t now_ms)
{
    t->lit = lit_now;
    t->last_lit_ms = now_ms;
    t->seen = lit_now;
}

void turn_edge(turn_t *t, bool lit, uint32_t now_ms)
{
    /* Both lit->off and off->lit mark the lamp as recently lit. */
    if (lit || t->lit) {
        t->last_lit_ms = now_ms;
        t->seen = true;
    }
    t->lit = lit;
}

bool turn_lit(const turn_t *t)
{
    return t->lit;
}

bool turn_active(const turn_t *t, uint32_t now_ms)
{
    uint32_t s = port_irq_save();
    bool lit = t->lit;
    bool seen = t->seen;
    uint32_t last = t->last_lit_ms;
    port_irq_restore(s);

    if (lit) {
        return true;
    }
    return seen && (uint32_t)(now_ms - last) < TURN_HOLD_MS;
}
