/*
 * fault_log.h - small ring log of boots and faults in FRAM (16 entries).
 *
 * One entry is written at boot (reset cause) and one when a fault bit sets for the first time
 * this power cycle. Each write is a single 12-byte entry (~25 us on SPI1, no busy wait).
 * Entries carry a sequence number and check byte: init finds the newest valid one, so a write cut
 * short by power loss only loses that entry. No head index is stored.
 */
#ifndef APP_FAULT_LOG_H
#define APP_FAULT_LOG_H

#include "../port.h"

#define FAULT_LOG_ENTRIES 16u
#define FAULT_LOG_ENTRY_BYTES 12u

/* Reset cause (mapped from the MCU reset flags by the caller). */
typedef enum {
    RESET_NONE = 0,      /* fault entry, not a boot */
    RESET_POWER,         /* power-on or brownout */
    RESET_PIN,           /* NRST pin */
    RESET_SOFTWARE,      /* NVIC_SystemReset */
    RESET_IWDG,
    RESET_WWDG,
    RESET_LOWPOWER,
    RESET_OPTBYTE,
    RESET_UNKNOWN,
} reset_cause_t;

typedef struct {
    uint16_t seq;        /* increases by 1 per entry (wraps) */
    uint16_t boot;       /* boot count when written */
    uint16_t faults;     /* fault bits at the time */
    uint8_t reset;       /* reset_cause_t; RESET_NONE for a fault entry */
    uint8_t check;       /* CRC-32 low byte over the entry (check = 0), xor 0x5A */
    uint32_t odo_km;
} fault_entry_t;

/*
 * Find the newest entry, then log this boot. Call after fram_init() and odo_init().
 * Does nothing (and stays disabled) if fram_ok is false.
 */
void fault_log_init(bool fram_ok, reset_cause_t reset, uint32_t faults, uint32_t odo_km);

/* Task context, any rate: logs an entry when a fault bit sets that wasn't logged this power cycle. */
void fault_log_update(uint32_t faults, uint32_t odo_km);

/* Boot count (1 = first boot with an empty log). */
uint16_t fault_log_boot_count(void);

/* Read entry i (0 = newest). Returns false if there is no valid entry there. */
bool fault_log_get(unsigned i, fault_entry_t *e);

#endif /* APP_FAULT_LOG_H */
