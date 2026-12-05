/*
 * port_stm32.c - app/port.h on top of the STM32 HAL (brain Rev A).
 *
 * Hand-written; CubeMX does not touch this file.
 * SPI is blocking (polled). The shared SPI1 bus is only used from task context (see port.h).
 */
#include "port.h"

#include <stdarg.h>
#include <stdio.h>

#include "main.h"
#include "spi.h"
#include "usart.h"

#define SPI_TIMEOUT_MS   100u
#define SPI_CHUNK        64u    /* stack buffer for tx == NULL / rx == NULL transfers */
#define LOG_LINE_MAX     160u
#define LOG_TIMEOUT_MS   50u    /* ~14 ms for a full line at 115200 */

/* ---- SPI1 chip selects ---------------------------------------------------- */

static void cs_write(port_cs_t cs, GPIO_PinState level)
{
    switch (cs) {
    case PORT_CS_CAN:   HAL_GPIO_WritePin(CAN_CS_GPIO_Port, CAN_CS_Pin, level); break;
    case PORT_CS_FRAM:  HAL_GPIO_WritePin(FRAM_CS_GPIO_Port, FRAM_CS_Pin, level); break;
    case PORT_CS_FLASH: HAL_GPIO_WritePin(FLASH_CS_GPIO_Port, FLASH_CS_Pin, level); break;
    default: break;
    }
}

void port_spi_select(port_cs_t cs)   { cs_write(cs, GPIO_PIN_RESET); }
void port_spi_deselect(port_cs_t cs) { cs_write(cs, GPIO_PIN_SET); }

/* ---- SPI1 transfer -------------------------------------------------------- */

app_status_t port_spi_xfer(const uint8_t *tx, uint8_t *rx, size_t len)
{
    HAL_StatusTypeDef st = HAL_OK;

    if (len == 0u) {
        return APP_OK;
    }

    if (tx != NULL && rx != NULL) {
        /* HAL takes a 16-bit length. */
        while (len > 0u && st == HAL_OK) {
            uint16_t n = (len > 0xFFFFu) ? 0xFFFFu : (uint16_t)len;
            st = HAL_SPI_TransmitReceive(&hspi1, (uint8_t *)tx, rx, n, SPI_TIMEOUT_MS);
            tx += n;
            rx += n;
            len -= n;
        }
    } else {
        /* One side missing: fill/discard through a small buffer so the bus is always full duplex. */
        uint8_t fill[SPI_CHUNK];
        uint8_t sink[SPI_CHUNK];
        if (tx == NULL) {
            for (size_t i = 0; i < SPI_CHUNK; i++) {
                fill[i] = 0xFFu;
            }
        }
        while (len > 0u && st == HAL_OK) {
            uint16_t n = (len > SPI_CHUNK) ? (uint16_t)SPI_CHUNK : (uint16_t)len;
            st = HAL_SPI_TransmitReceive(&hspi1,
                                         (uint8_t *)(tx != NULL ? tx : fill),
                                         (rx != NULL ? rx : sink),
                                         n, SPI_TIMEOUT_MS);
            if (tx != NULL) tx += n;
            if (rx != NULL) rx += n;
            len -= n;
        }
    }

    if (st == HAL_OK) {
        return APP_OK;
    }
    return (st == HAL_TIMEOUT) ? APP_ERR_TIMEOUT : APP_ERR;
}

/* ---- Time and critical sections ------------------------------------------- */

uint32_t port_millis(void)
{
    return HAL_GetTick();
}

uint32_t port_irq_save(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    return primask;
}

void port_irq_restore(uint32_t state)
{
    __set_PRIMASK(state);
}

/* ---- Debug log (USART1 TX on PB6, single-wire mode, TX only) -------------- */

static void log_init_once(void)
{
    static bool done;
    if (done) {
        return;
    }
    done = true;

    /* CubeMX configures the single-wire pin as open-drain with a pull-up. There is no other
     * device on the line, so drive it push-pull for clean edges into the USB-serial adapter. */
    GPIO_InitTypeDef g = {0};
    g.Pin = UART_TX_Pin;
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    g.Alternate = GPIO_AF7_USART1;
    HAL_GPIO_Init(UART_TX_GPIO_Port, &g);

    (void)HAL_HalfDuplex_EnableTransmitter(&huart1);
}

void port_log(const char *fmt, ...)
{
    static char line[LOG_LINE_MAX];
    va_list ap;
    int n;

    log_init_once();

    va_start(ap, fmt);
    n = vsnprintf(line, sizeof line, fmt, ap);
    va_end(ap);
    if (n <= 0) {
        return;
    }
    if ((size_t)n >= sizeof line) {
        n = (int)sizeof line - 1;   /* truncated */
    }
    (void)HAL_UART_Transmit(&huart1, (const uint8_t *)line, (uint16_t)n, LOG_TIMEOUT_MS);
}
