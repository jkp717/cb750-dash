# CB750 brain firmware

Firmware for the CB750K brain board (STM32WB1MMC = STM32WB15 module). Hardware: `../cb750_brain_kicad_revA`
(see its `HANDOFF.md`).

## Layout

| Path | What |
|---|---|
| `docs/cubemx_checklist.md` | How to generate the STM32CubeIDE project (done on the desktop). |
| `cb750_brain/` | CubeIDE project (generated; not created yet). |
| `app/` | Hand-written, hardware-independent modules. Added to the CubeIDE project's source and include paths. |
| `app/port.h` | The only hardware interface the modules use (SPI + chip selects, ms tick, IRQ lock, log). Implement it once in the CubeIDE project on top of HAL. |
| `tests/` | Host unit tests with a fake port (emulated FRAM). `make -C tests` (add `SAN=` on MinGW). |

## Modules (app/)

| Module | Purpose |
|---|---|
| `util/crc32` | CRC-32 for FRAM records. |
| `drivers/fram` | FM25V02A SPI F-RAM (ID check, read, write). |
| `drivers/spiflash` | W25Q128JV SPI NOR (ID check, read, page program, 4K/64K erase; non-blocking erase). |
| `inputs/pulse_meter` | Speed and RPM from TIM2 capture timestamps: blanking, averaging, decay, timeout; unit conversions. |
| `inputs/debounce` | Counter debounce for polled inputs (neutral, oil-low, high beam). |
| `inputs/turn` | Turn lamp state + 1 s "active" hold. |
| `inputs/analog` | VDDA from VREFINT, VIN, oil temperature (AEM 30-2012), open/short detection, low-pass filter. |
| `storage/rec_store` | Power-fail-safe FRAM record: two copies, sequence number, CRC. |
| `storage/settings` | User settings with defaults and range checks. |
| `storage/odometer` | Odometer, trips A/B, maintenance reference points (integer metres). |
| `logic/warnings` | Indicator and warning bits (oil lamp vs. oil pressure warning, battery, oil temp). |

## Not done yet

- MCP2518FD driver (port of Microchip's `drv_canfdspi`) and CAN message definitions (IDs and layouts not assigned yet).
- `port_stm32.c` and the main task loop (needs the generated project).
- BLE: ANCS + CTS clients.
- Bootloader / OTA.

## Placeholders to confirm

- Tyre circumference default 2040 mm (measure).
- Oil hot threshold default 130 °C (confirm for the air-cooled engine).
- Maintenance items and intervals (all disabled).
- Oil temperature curve uses only the 5 AEM points in HANDOFF.md; add the full table for better accuracy below 60 °C.
