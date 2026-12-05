/*
 * bringup_hw.h - board hooks the bring-up test needs on top of app/port.h.
 *
 * Implemented in the CubeIDE project (BRINGUP build configuration only), e.g. Core/Src/bringup_hw_stm32.c.
 * On the PC, tests/fake_bringup_hw.c implements them.
 */
#ifndef BRINGUP_HW_H
#define BRINGUP_HW_H

#include <stdbool.h>
#include <stdint.h>

/* STATUS_LED (PB0, active high). Only toggled slowly (RF-sensitive pin). */
void bu_hw_led(bool on);

/* Clocks. */
bool bu_hw_hse_ready(void);   /* 32 MHz HSE crystal running (HSERDY) */
bool bu_hw_lse_ready(void);   /* 32.768 kHz LSE crystal running (LSERDY) */
/* LSE frequency measured against the HSE-derived timer clock, in millihertz (32768000 nominal).
 * 0 if it could not be measured. Blocking is fine (bring-up only), but keep it under ~200 ms. */
uint32_t bu_hw_lse_millihz(void);

/* One ADC1 pass. Raw 12-bit codes plus the factory VREFINT calibration word (VREFINT_CAL). */
typedef struct {
    uint16_t vrefint;
    uint16_t vrefint_cal;
    uint16_t vin;    /* IN4  PA9 */
    uint16_t oilt;   /* IN8  PA3 */
    uint16_t aux;    /* IN7  PA2 */
} bu_adc_t;
bool bu_hw_adc_read(bu_adc_t *out);

/* Raw pin levels (1 = high), read directly from the GPIO input registers. */
enum {
    BU_PIN_NEUTRAL  = 1u << 0,  /* PA10, high = neutral */
    BU_PIN_OIL_LOW  = 1u << 1,  /* PA11, high = oil pressure low */
    BU_PIN_HIBEAM_N = 1u << 2,  /* PB8,  low = high beam on */
    BU_PIN_TURN_L_N = 1u << 3,  /* PA8,  low = left lamp lit */
    BU_PIN_TURN_R_N = 1u << 4,  /* PB7,  low = right lamp lit */
    BU_PIN_CAN_INT_N = 1u << 5, /* PA12, low = MCP2518FD interrupt */
};
uint8_t bu_hw_pins(void);

/* TIM2 counter (1 us). The TIM2 capture ISR calls bringup_on_capture(). */
uint32_t bu_hw_now_us(void);

/* BLE stack state. The normal STM32_WPAN start-up (MX_APPE_Init + the sequencer) starts advertising
 * on its own; this only reports how far it got. Called from the main loop, every BU_BLE_POLL_MS. */
typedef enum {
    BU_BLE_STARTING = 0,  /* stack not up yet */
    BU_BLE_ADVERTISING,   /* advertising (or already connected) */
    BU_BLE_FAILED,        /* the stack answered with an error */
} bu_ble_state_t;
bu_ble_state_t bu_hw_ble_state(void);

/* Board glue (Core/Src/bringup_hw_stm32.c), called from main.c in the BRINGUP build. */
void bringup_board_start(void);   /* USER CODE BEGIN 2, before MX_APPE_Init() */
void bringup_board_poll(void);    /* USER CODE BEGIN 3, after MX_APPE_Process() */

#endif /* BRINGUP_HW_H */
