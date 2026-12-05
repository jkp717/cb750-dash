/*
 * debounce.h - counter debounce for the polled digital inputs.
 * Call debounce_sample() at a fixed rate (e.g. every 5 ms) with the raw pin level
 * already converted to "active" (true = neutral / oil low / high beam on).
 */
#ifndef APP_DEBOUNCE_H
#define APP_DEBOUNCE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t threshold; /* consecutive samples needed to change state */
    uint8_t count;
    bool state;
} debounce_t;

void debounce_init(debounce_t *d, uint8_t threshold, bool initial);

/* Returns the debounced state. */
bool debounce_sample(debounce_t *d, bool raw);

#endif /* APP_DEBOUNCE_H */
