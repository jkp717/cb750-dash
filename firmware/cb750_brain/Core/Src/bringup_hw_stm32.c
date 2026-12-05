/*
 * bringup_hw_stm32.c - bringup/bringup_hw.h on the STM32 HAL, and the BRINGUP-build glue for main.c.
 *
 * Hand-written; CubeMX does not touch this file. Only built in the BRINGUP configuration
 * (preprocessor symbol BRINGUP); in that build app_main.c is empty and this replaces it.
 *
 * main.c (USER CODE sections):
 *   BEGIN 2:  bringup_board_start();   checks 1-8 (blocking), before MX_APPE_Init()
 *   BEGIN 3:  bringup_board_poll();    BLE check, then the live monitor
 */
#ifdef BRINGUP

#include "../../../bringup/bringup.h"

#include "main.h"
#include "adc.h"
#include "app_ble.h"
#include "app_main.h"
#include "rtc.h"
#include "tim.h"
#include "ble.h"

#include "port.h"

/* ADC1 regular sequence (CubeMX ranks 1-4), refreshed continuously by circular DMA. */
enum { ADC_VIN = 0, ADC_OILT, ADC_AUX, ADC_VREFINT, ADC_N };
static volatile uint16_t s_adc[ADC_N];
static bool s_adc_ok;

static bu_report_t s_rep;

/* ---- bringup_hw.h ---------------------------------------------------------------------------- */

void bu_hw_led(bool on)
{
    HAL_GPIO_WritePin(STATUS_LED_GPIO_Port, STATUS_LED_Pin, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

bool bu_hw_hse_ready(void)
{
    return __HAL_RCC_GET_FLAG(RCC_FLAG_HSERDY) != 0u;
}

bool bu_hw_lse_ready(void)
{
    return __HAL_RCC_GET_FLAG(RCC_FLAG_LSERDY) != 0u;
}

/* The RTC runs on the LSE. Its sub-second counter (RTC_SSR) steps at LSE / (PREDIV_A + 1), 2048 Hz
 * here. Count SSR steps against TIM2 (1 us, from the HSE through the PLL) for about 250 ms.
 * Shadow registers are bypassed while measuring so each step is seen within a few CPU cycles. */
#define LSE_MEAS_STEPS     512u
#define LSE_STEP_TIMEOUT_US 5000u

static bool ssr_wait_step(uint32_t *ssr, uint32_t *t_us)
{
    uint32_t t0 = __HAL_TIM_GET_COUNTER(&htim2);
    for (;;) {
        uint32_t a = RTC->SSR;
        uint32_t t = __HAL_TIM_GET_COUNTER(&htim2);
        uint32_t b = RTC->SSR;
        if (a == b && a != *ssr) {   /* two equal reads: not caught mid-update */
            *ssr = a;
            *t_us = t;
            return true;
        }
        if ((uint32_t)(t - t0) > LSE_STEP_TIMEOUT_US) {
            return false;
        }
    }
}

uint32_t bu_hw_lse_millihz(void)
{
    uint32_t prediv_a = ((RTC->PRER & RTC_PRER_PREDIV_A) >> RTC_PRER_PREDIV_A_Pos) + 1u;
    uint32_t ssr = RTC->SSR;
    uint32_t t_first = 0, t_last = 0;
    bool ok;

    HAL_RTCEx_EnableBypassShadow(&hrtc);
    ok = ssr_wait_step(&ssr, &t_first);          /* sync to a step edge */
    for (uint32_t i = 0; ok && i < LSE_MEAS_STEPS; i++) {
        ok = ssr_wait_step(&ssr, &t_last);
    }
    HAL_RTCEx_DisableBypassShadow(&hrtc);

    uint32_t dt_us = t_last - t_first;
    if (!ok || dt_us == 0u) {
        return 0u;
    }
    /* f = steps * (PREDIV_A + 1) / dt  ->  mHz = steps * (PREDIV_A + 1) * 1e9 / dt_us */
    return (uint32_t)(((uint64_t)LSE_MEAS_STEPS * prediv_a * 1000000000ull + dt_us / 2u) / dt_us);
}

bool bu_hw_adc_read(bu_adc_t *out)
{
    if (!s_adc_ok) {
        return false;
    }
    out->vin = s_adc[ADC_VIN];
    out->oilt = s_adc[ADC_OILT];
    out->aux = s_adc[ADC_AUX];
    out->vrefint = s_adc[ADC_VREFINT];
    out->vrefint_cal = *VREFINT_CAL_ADDR;
    return true;
}

uint8_t bu_hw_pins(void)
{
    uint8_t p = 0;
    if (HAL_GPIO_ReadPin(NEUTRAL_GPIO_Port, NEUTRAL_Pin) == GPIO_PIN_SET)   p |= BU_PIN_NEUTRAL;
    if (HAL_GPIO_ReadPin(OIL_LOW_GPIO_Port, OIL_LOW_Pin) == GPIO_PIN_SET)   p |= BU_PIN_OIL_LOW;
    if (HAL_GPIO_ReadPin(HIBEAM_N_GPIO_Port, HIBEAM_N_Pin) == GPIO_PIN_SET) p |= BU_PIN_HIBEAM_N;
    if (HAL_GPIO_ReadPin(TURN_L_N_GPIO_Port, TURN_L_N_Pin) == GPIO_PIN_SET) p |= BU_PIN_TURN_L_N;
    if (HAL_GPIO_ReadPin(TURN_R_N_GPIO_Port, TURN_R_N_Pin) == GPIO_PIN_SET) p |= BU_PIN_TURN_R_N;
    if (HAL_GPIO_ReadPin(CAN_INT_GPIO_Port, CAN_INT_Pin) == GPIO_PIN_SET)   p |= BU_PIN_CAN_INT_N;
    return p;
}

uint32_t bu_hw_now_us(void)
{
    return __HAL_TIM_GET_COUNTER(&htim2);
}

/* APP_BLE_Init() (run by the sequencer once CPU2 is up) leaves APP_BLE_IDLE when it starts
 * advertising. Then ask the stack itself: link status 0x01 = advertising, 0x02/0x05 = connected. */
bu_ble_state_t bu_hw_ble_state(void)
{
    if (APP_BLE_Get_Server_Connection_Status() == APP_BLE_IDLE) {
        return BU_BLE_STARTING;
    }
    uint8_t status[8];
    uint16_t handle[8];
    if (aci_hal_get_link_status(status, handle) != BLE_STATUS_SUCCESS) {
        return BU_BLE_FAILED;
    }
    for (unsigned i = 0; i < sizeof status; i++) {
        if (status[i] == 0x01u || status[i] == 0x02u || status[i] == 0x05u) {
            return BU_BLE_ADVERTISING;
        }
    }
    return BU_BLE_STARTING;
}

/* ---- main.c glue ----------------------------------------------------------------------------- */

void bringup_board_start(void)
{
    port_log("\r\n%s, built " __DATE__ " " __TIME__ "\r\n", BU_FW_TAG);

    /* All chip selects high before any SPI traffic (CubeMX already does this; be sure). */
    port_spi_deselect(PORT_CS_CAN);
    port_spi_deselect(PORT_CS_FRAM);
    port_spi_deselect(PORT_CS_FLASH);

    s_adc_ok = HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED) == HAL_OK &&
               HAL_ADC_Start_DMA(&hadc1, (uint32_t *)(void *)s_adc, ADC_N) == HAL_OK;
    if (s_adc_ok) {
        __HAL_DMA_DISABLE_IT(hadc1.DMA_Handle, DMA_IT_TC | DMA_IT_HT);
        HAL_Delay(2);   /* first full pass of the sequence */
    }

    bringup_init();
    if (HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1) != HAL_OK ||
        HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_2) != HAL_OK) {
        port_log("TIM2: start failed (LSE and speed/RPM readings will be wrong)\r\n");
    }

    bringup_run_checks(&s_rep);
}

void bringup_board_poll(void)
{
    bringup_poll(&s_rep, HAL_GetTick());
}

/* ---- HAL callbacks --------------------------------------------------------------------------- */

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance != TIM2) {
        return;
    }
    if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1) {
        bringup_on_capture(1u, HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1));
    } else if (htim->Channel == HAL_TIM_ACTIVE_CHANNEL_2) {
        bringup_on_capture(2u, HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_2));
    }
}

/* The EXTI lines (turn lamps, CAN_INT) stay enabled; the monitor reads the pins directly, so the
 * HAL's empty weak HAL_GPIO_EXTI_Callback() is enough. */

/* ---- app_main.h stubs for the BLE code -------------------------------------------------------- */

void app_set_time(uint8_t hour, uint8_t minute, uint8_t second)
{
    port_log("BLE: phone time %02u:%02u:%02u\r\n", hour, minute, second);
}

void app_set_phone_state(bool connected, bool bonded)
{
    port_log("BLE: phone %s%s\r\n", connected ? "connected" : "disconnected", bonded ? ", bonded" : "");
}

void app_phone_alert(uint8_t type, const char *text, uint8_t len)
{
    port_log("BLE: phone alert type %u: %.*s\r\n", type, (int)len, text);
}

#else
typedef int bringup_hw_not_built_t; /* avoid an empty translation unit */
#endif /* BRINGUP */
