/*
 * bringup.h - first power-on test for the brain board (BRINGUP build configuration).
 *
 * Part 1, bringup_run_checks(): automatic checks, each PASS / WARN / FAIL, printed over the UART log.
 *         The BLE check is left pending: the stack only starts once the main loop runs.
 * Part 2, bringup_poll(): finishes the BLE check and prints the summary, then a live input monitor
 *         printed 4 times a second, CAN frames received are printed, a CAN test frame goes out once a
 *         second, and the status LED shows the result.
 *
 * Board glue for the BRINGUP build (Core/Src/bringup_hw_stm32.c): bringup_board_start() before
 * MX_APPE_Init(), bringup_board_poll() in the main loop after MX_APPE_Process().
 * Procedure and expected readings: bringup/CHECKLIST.md.
 */
#ifndef BRINGUP_H
#define BRINGUP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "bringup_hw.h"
#include "../app/storage/flash_map.h"

#define BU_FW_TAG "cb750 brain bring-up v1"

/* Check numbers double as the LED blink code of the first failure. */
typedef enum {
    BU_CHK_CLOCKS = 1,
    BU_CHK_VDDA,
    BU_CHK_VIN,
    BU_CHK_FRAM,
    BU_CHK_FLASH,
    BU_CHK_CAN_CTRL,     /* MCP2518FD reset, oscillator, SPI, RAM, internal loopback */
    BU_CHK_CAN_INT,      /* nINT line (PA12) goes low on a received frame */
    BU_CHK_CAN_BUS,      /* frame acknowledged on the real bus (needs another node + termination) */
    BU_CHK_BLE,
    BU_CHK_COUNT = BU_CHK_BLE
} bu_check_t;

typedef enum { BU_PASS = 0, BU_WARN, BU_FAIL, BU_NOT_RUN } bu_result_t;

typedef struct {
    bu_result_t result[BU_CHK_COUNT + 1]; /* index by bu_check_t; [0] unused */
    uint8_t n_fail, n_warn;
    uint8_t first_fail;                   /* bu_check_t, 0 if none */
    bool ble_started;                     /* BLE check timing (bringup_poll) */
    uint32_t ble_t0, ble_t_check;
} bu_report_t;

/* Limits. */
#define BU_VDDA_MIN_MV 3200u
#define BU_VDDA_MAX_MV 3400u
#define BU_VIN_MIN_MV  9000u
#define BU_VIN_MAX_MV  16000u
#define BU_LSE_NOM_MILLIHZ 32768000u
#define BU_LSE_TOL_PPM     500u   /* crystal +-20 ppm plus load-cap and measurement error */

/* Scratch areas. FRAM: the original contents are saved and put back. Flash: the sector is reserved
 * for this test (flash_map.h), so it is just left erased afterwards. */
#define BU_FRAM_SCRATCH  0x7F00u  /* last 256 B of FRAM (free in fram_map.h) */
#define BU_FRAM_SCRATCH_LEN 256u
#define BU_FLASH_SCRATCH FLASH_TEST_SECTOR

/* BLE: the stack must be advertising within this long after the first bringup_poll(). */
#define BU_BLE_TIMEOUT_MS 5000u
#define BU_BLE_POLL_MS    100u

/* CAN IDs used by the test. 0x13E passes the brain's RX filter (loopback); 0x150 is in the spare block. */
#define BU_CAN_LOOP_ID 0x13Eu
#define BU_CAN_TEST_ID 0x150u

/* Set up internal state. Call before the TIM2 capture interrupts are enabled. */
void bringup_init(void);

/* Run checks 1-8 once and print each result. Blocking (a few seconds at most). BLE stays BU_NOT_RUN. */
void bringup_run_checks(bu_report_t *rep);

/* Call continuously from the main loop with the ms tick after bringup_run_checks(). Finishes the BLE
 * check (prints the summary when it is done), then runs the live monitor. */
void bringup_poll(bu_report_t *rep, uint32_t now_ms);

/* TIM2 capture ISR hook. ch 1 = speed (PA0), 2 = RPM (PA1); capture_us = CCR value. */
void bringup_on_capture(uint8_t ch, uint32_t capture_us);

/* ---- pieces exposed for the host tests -------------------------------------------------- */

/* Result for one check given a measured value and limits. */
bu_result_t bu_eval_range(uint32_t value, uint32_t min, uint32_t max);
bool bu_lse_ok(uint32_t millihz);

/* Record a result into the report (keeps counts and first_fail). */
void bu_report_set(bu_report_t *rep, bu_check_t chk, bu_result_t r);
void bu_report_clear(bu_report_t *rep);

/* LED pattern at time t (ms since the checks ended):
 *   checks still running : rep == NULL -> 1 Hz blink
 *   all pass (WARN ok)   : on
 *   failure              : first_fail short blinks (250 ms on / 250 ms off), then 1.5 s off, repeat */
bool bu_led_state(const bu_report_t *rep, uint32_t t_ms);

/* Live values. */
typedef struct {
    uint32_t vdda_mv, vin_mv, aux_mv;
    uint16_t oilt_raw;
    uint8_t pins;                  /* BU_PIN_* raw levels */
    uint32_t spd_period_us, rpm_period_us;
    uint32_t spd_count, rpm_count; /* edges since start */
} bu_live_t;

/* One monitor line (no newline). Returns the length written, like snprintf. */
int bu_format_live(char *buf, size_t n, const bu_live_t *v);

/* Frequency in 0.01 Hz from a period in us (0 if stopped). */
uint32_t bu_centihz(uint32_t period_us);

/* Individual checks (also used by the tests). */
bu_result_t bu_check_fram(void);
bu_result_t bu_check_flash(void);
bu_result_t bu_check_can_ctrl(bool *int_seen);
bu_result_t bu_check_can_bus(void);

#endif /* BRINGUP_H */
