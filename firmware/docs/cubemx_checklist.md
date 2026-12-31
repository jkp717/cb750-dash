# CubeMX settings — CB750 brain (STM32WB1MMC)

The settings in `cb750_brain/cb750_brain.ioc`, with the reasons. Use this to check the `.ioc` or to rebuild it.
Pin, clock and peripheral changes go in the `.ioc` (standalone STM32CubeMX; CubeIDE 2.x no longer includes it)
and in this file. Code between `USER CODE BEGIN/END` survives regeneration.

Sources: DS13258 Rev 10 (STM32WB15CC), DS14096 Rev 8 (STM32WB1MMC), `hardware/brain_revA/HANDOFF.md` section 7.

## Project

- Empty **STM32WB1MMCHx** project in CubeMX (not an ST example: those are for the Nucleo and our pins differ).
  Toolchain STM32CubeIDE; one `.c/.h` pair per peripheral; keep user code on regeneration.
- Open it in CubeIDE with a workspace folder **outside** the repo.
- If BLE won't start, compare RCC, HSEM/IPCC/RF/RTC and STM32_WPAN settings with ST's
  `Projects/NUCLEO-WB15CC/Applications/BLE/BLE_p2pServer/BLE_p2pServer.ioc` (look, don't copy).

## Clocks and power

Enable RCC HSE and LSE (Crystal/Ceramic Resonator) and the RTC first, or the Clock tab greys their muxes out.
- HSE 32 MHz and LSE 32.768 kHz crystals (in the module). Not bypass. **Don't touch HSE tuning** (DS14096).
- SYSCLK = PLL from HSE → **64 MHz**; HCLK1/APB1/APB2 64 MHz; HCLK2 (CPU2) and HCLK4 32 MHz.
- RTC clock = LSE, RF wakeup = LSE, SMPS clock = HSE.
- **SMPS on:** STM32_WPAN → Generic parameters → `CFG_USE_SMPS` = Enabled. DS14096 §3.1: the module's SMPS
  parts are always on; ST's B-WB1M-WPAN1 examples leave it off, don't copy them. `Init_Smps()` sets 1.4 V, which
  caps RF output at +3.7 dBm (we use −0.15 dBm).
- VBAT: tied to 3V3, no backup. Defaults.

## Debug / system

- SYS → Debug: **Serial Wire** (PA13, PA14). No SWO on this module. Timebase: SysTick.
- Free pins: analog ("Set all free pins as analog").

## Pins

| Pin | Label | Mode | Settings |
|---|---|---|---|
| PA0 | SPEED_N | TIM2_CH1 | Input capture |
| PA1 | RPM | TIM2_CH2 | Input capture |
| PA2 | AUX_IO | ADC1_IN7 | Analog (spare) |
| PA3 | OILT_SENSE | ADC1_IN8 | Analog |
| PA4 | CAN_CS | GPIO_Output | Push-pull, **initial High**, no pull, Medium |
| PA5 / PA6 / PA7 | SPI_SCK / SPI_MISO / SPI_MOSI | SPI1 | |
| PA8 | TURN_L_N | GPIO_EXTI8 | Rising + falling, no pull |
| PA9 | VIN_SENSE | ADC1_IN4 | Analog |
| PA10 | NEUTRAL | GPIO_Input | No pull (polled) |
| PA11 | OIL_LOW | GPIO_Input | No pull (polled) |
| PA12 | CAN_INT | GPIO_EXTI12 | Falling, no pull (10 k external) |
| PA13 / PA14 | SWDIO / SWCLK | SYS | |
| PB0 | STATUS_LED | GPIO_Output | Push-pull, initial Low, **speed Low** (RF-sensitive) |
| PB1, PB2 | — | reset state | Don't assign (RF-sensitive) |
| PB4 | FRAM_CS | GPIO_Output | Push-pull, **initial High**, no pull, Medium |
| PB5 | FLASH_CS | GPIO_Output | Push-pull, **initial High**, no pull, Medium |
| PB6 | UART_TX | USART1_TX | See USART1 |
| PB7 | TURN_R_N | GPIO_EXTI7 | Rising + falling, no pull |
| PB8 | HIBEAM_N | GPIO_Input | No pull (polled) |

- PA8 and PB8 share EXTI8: turn L gets the interrupt (its edges go to the gauge at once); high beam is polled.
- The 74LVC14 drives all digital inputs push-pull, so no internal pulls.

## TIM2 (32-bit): speed and RPM capture

- Internal clock, **prescaler 63** (1 µs tick), period 0xFFFFFFFF, up-counting. NVIC TIM2 on.
- CH1 (speed): direct, **rising edge**, DIV1, filter 8. CH2 (RPM): direct, **falling edge** (start of spark), DIV1, filter 8.
- Blanking, timeouts and averaging are in software.

## ADC1

- Scan of 4: **IN4** (VIN), **IN8** (oil temp), **IN7** (AUX), **VREFINT** (IN13), in that order. 12-bit, right aligned.
- **Clock Prescaler: Synchronous clock mode divided by 4** (`ADC_CLOCK_SYNC_PCLK_DIV4`): PCLK2 64 MHz / 4 =
  16 MHz. Not the asynchronous HSI clock: on the first board, calibration hung (ADCAL stuck at 1) on the async
  clock and completed at once on PCLK (bring-up, 2026-12-31). Divide by 4 rather than 2 keeps f_ADC at 16 MHz,
  well inside the datasheet limit.
- Continuous, DMA continuous requests, overrun overwrites. Sampling 160.5 cycles (high-impedance sources).
- DMA1 channel, circular, half-word, memory increment.
- Analog watchdog 1 on IN4 configured with its interrupt off (unused; no brownout save).
- Calibration runs in code (`HAL_ADCEx_Calibration_Start`).

## USART1: debug log, TX only on PB6

No RX pin is free (PA10 and PB7 are inputs). Mode **Single Wire (Half-Duplex)** on PB6, 115200 8N1. PB6 must be
AF push-pull. `port_stm32.c` calls `HAL_HalfDuplex_EnableTransmitter()` at start.

## SPI1: shared bus (CAN controller, FRAM, flash)

- Full-duplex master, **hardware NSS off** (three GPIO chip selects), 8-bit, MSB first, mode 0.
- Prescaler **/8 → 8 MHz** (/4 = 16 MHz later; MCP2518FD max 17 MHz). CRC off.
- DMA: SPI1_RX and SPI1_TX on DMA1, normal, byte. NVIC SPI1 on.

## Other peripherals

- **RTC:** clock source + calendar on (time comes from the phone).
- **CRC:** off. FRAM records use the software CRC-32 in `app/util/crc32.c` so host tests and the board agree.
- **IWDG:** off for now; enable later.
- **HSEM, IPCC, RNG, RF:** on (the wireless stack needs them).

## STM32_WPAN (BLE)

- BLE on; CubeMX adds the sequencer. Application type **P2P Server** for now. To remove it later see
  "Not done yet" in `firmware/README.md` (disabling it alone deletes `app_ble.c`).
- **LOCAL_NAME** and **GAP Device Name**: `CB750`.

| Parameter | Value | Why |
|---|---|---|
| `CFG_BONDING_MODE` | 1 | The iPhone must stay paired for ANCS. |
| `CFG_ENCRYPTION_KEY_SIZE_MAX` / `_MIN` | 16 / 8 (default) | iPhones use 16. |
| `CFG_SC_SUPPORT` | enabled and mandatory | Every ANCS iPhone supports it. If pairing ever fails, try "optional". |
| `CFG_BLE_IR`, `CFG_BLE_ER` | defaults | Anything set here lands in the public repo; per-board keys are a firmware to-do. |
| `CFG_KEYPRESS_NOTIFICATION_SUPPORT` | 0 | No keypad. |

IO capability (No Input/No Output) and MITM (not required) aren't on this screen: the `USER CODE` block in
`STM32_WPAN/App/app_ble.c` overrides the generated values.

## CPU2 wireless stack (once per board, STM32CubeProgrammer over SWD)

- **Full stack** `stm32wb1x_BLE_Stack_full_fw.bin` (CubeWB V1.25.0) at **0x08022800**. The light stack has no GATT
  client, so no ANCS/CTS.
- Update FUS first if "Read FUS infos" shows an old version (`stm32wb1x_FUS_fw.bin` at 0x08040000; release notes
  steps 4–5). The table addresses assume a fresh part (SFSA = 0x8C); on a part with a stack already, follow the
  release notes' adjustment rule.
- Afterwards **SFSA must be 0x45** (0x08000000 + 0x45 × 2 KB = 0x08022800). The linker script ends CPU1 flash there
  (138 KB); if SFSA differs, change `FLASH LENGTH` in `cb750_brain/STM32WB1MMCHX_FLASH.ld`.
