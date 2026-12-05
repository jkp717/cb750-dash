/*
 * app_main.h - brain application: start-up and the periodic jobs.
 *
 * Hooks in CubeMX-generated main.c (USER CODE sections):
 *   USER CODE BEGIN 2:  app_main_init();     after all MX_*_Init(), before MX_APPE_Init()
 *   USER CODE BEGIN 3:  app_main_poll();     every pass of the main loop, after MX_APPE_Process()
 *
 * app_main_poll() never blocks for long: it runs whichever jobs are due (5/10/20/50 ms ...) and
 * returns. BLE events are handled by the ST sequencer in MX_APPE_Process() between calls.
 * The HAL callbacks for TIM2 input capture and the EXTI lines are defined in app_main.c.
 */
#ifndef APP_MAIN_H
#define APP_MAIN_H

#include <stdbool.h>
#include <stdint.h>

#define FW_VERSION_MAJOR 0u
#define FW_VERSION_MINOR 1u
#define FW_VERSION_PATCH 0u

void app_main_init(void);
void app_main_poll(void);

/* For the BLE code (later): set the clock from the phone (CTS) and report the phone state. */
void app_set_time(uint8_t hour, uint8_t minute, uint8_t second);
void app_set_phone_state(bool connected, bool bonded);

#endif /* APP_MAIN_H */
