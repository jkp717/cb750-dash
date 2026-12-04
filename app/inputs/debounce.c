/* debounce.c */
#include "debounce.h"

void debounce_init(debounce_t *d, uint8_t threshold, bool initial)
{
    d->threshold = threshold ? threshold : 1u;
    d->count = 0;
    d->state = initial;
}

bool debounce_sample(debounce_t *d, bool raw)
{
    if (raw == d->state) {
        d->count = 0;
    } else if (++d->count >= d->threshold) {
        d->state = raw;
        d->count = 0;
    }
    return d->state;
}
