# cb750-dash — CB750 brain firmware

Firmware for the CB750K brain board (STM32WB1MMC = STM32WB15 module). Hardware: `../hardware/brain_revA`
(see its `HANDOFF.md`).

## Layout

| Path | What |
|---|---|
| `docs/` | `can_protocol.md` (brain ↔ gauge CAN), `cubemx_checklist.md` (CubeMX settings and BLE stack install). |
| `cb750_brain/` | CubeIDE project (generated from `cb750_brain.ioc`). Hand-written files: `Core/Src/app_main.c`, `port_stm32.c`, `ble_glue.c`, `bringup_hw_stm32.c`; hooks in the `USER CODE` blocks of `main.c`, `rtc.c` and `STM32_WPAN/App/app_ble.c`. |
| `app/` | Hand-written, hardware-independent modules. Added to the CubeIDE project's source and include paths. |
| `app/port.h` | The only hardware interface the modules use (SPI + chip selects, ms tick, IRQ lock, log). Implement it once in the CubeIDE project on top of HAL. |
| `bringup/` | Bring-up firmware for a new board (separate `Debug_Bringup` build configuration, symbol `BRINGUP`): automatic checks, live input monitor, LED result code. Procedure in `bringup/CHECKLIST.md`. |
| `tests/` | Host unit tests with a fake port (emulated FRAM, flash, CAN). `make -C tests` (add `SAN=` on MinGW). |

## Modules (app/)

| Module | Purpose |
|---|---|
| `util/crc32` | CRC-32 for FRAM records. |
| `drivers/fram` | FM25V02A SPI F-RAM (ID check, read, write). |
| `drivers/mcp2518fd` | MCP2518FD CAN-FD controller: reset/osc/SPI check, ECC + RAM init, 500k/2M bit timing, TXQ + FD TX FIFO + 2 RX FIFOs, filters, XSTBY, error status. Written from the datasheet (not a port of `drv_canfdspi`). |
| `drivers/spiflash` | W25Q128JV SPI NOR (ID check, read, page program, 4K/64K erase; non-blocking erase). |
| `inputs/pulse_meter` | Speed and RPM from TIM2 capture timestamps: blanking, averaging, decay, timeout; unit conversions. Speed config (`speed_meter_cfg`) follows the magnet count: average over one wheel turn, blanking at 400 km/h, stopped below 3 mph. |
| `inputs/debounce` | Counter debounce for polled inputs (neutral, oil-low, high beam). |
| `inputs/turn` | Turn lamp state + 1 s "active" hold. |
| `inputs/analog` | VDDA from VREFINT, VIN, oil temperature (AEM 30-2012), open/short detection, low-pass filter. |
| `storage/rec_store` | Power-fail-safe FRAM record: two copies, sequence number, CRC. |
| `storage/settings` | User settings with defaults and range checks. |
| `storage/odometer` | Odometer, trips A/B, maintenance reference points (integer metres). |
| `storage/fault_log` | 16-entry FRAM ring log: one entry per boot (reset cause, boot count) and per newly set fault bit. |
| `logic/warnings` | Indicator and warning bits (oil lamp vs. oil pressure warning, battery, oil temp). |
| `ble/ancs` | Apple Notification Center Service client: Notification Source events, Get Notification Attributes requests, streaming Data Source parser, decline call. Forwards incoming/missed calls and texts from Messages. |
| `ble/cts` | Current Time Service value parsing/validation. |
| `ble/phone` | iPhone link state machine: security, ANCS + CTS discovery, subscriptions (Data Source before Notification Source), time read, GATT timeouts, re-advertising. |
| `ble/ble_port.h` | GATT-client operations the ST glue must provide (implemented in `cb750_brain/Core/Src/ble_glue.c`). |
| `can/can_msgs` | CAN IDs, rates, frame pack/unpack, phone-alert segmentation (`docs/can_protocol.md`). Shared with the gauge. |

## Not done yet

- Firmware-update frames (0x140–0x142): detailed design.
- First iPhone test, rest of it. Done 2026-12-31 on the first board: the app runs, the iPhone pairs, ANCS and CTS
  are found, and a call is forwarded as a phone alert. Still to check: the clock is actually set from CTS, alerts
  reach the gauge over CAN, a forgotten pairing can pair again. (Texting yourself is no test: iOS raises no
  notification for it. Call the phone from another one, with it locked.)
- Per-board BLE root keys (IR/ER): generate from the RNG at first boot, keep in FRAM, pass to the stack at init.
  The CubeMX defaults are public and the same on every board. Low risk meanwhile: privacy is off and LE Secure
  Connections doesn't derive the link key from ER.
- Remove the generated P2P Server demo service (harmless, empty handlers, but visible to a phone). Decided
  2026-12-07: keep it until the brain has a service of its own (e.g. OTA), then switch CubeMX to **Custom
  Template** with that service. Don't just disable Custom P2P Server: with no other service CubeMX deletes
  `app_ble.c` and its USER CODE. Custom Template with zero services doesn't compile either (empty enum in
  `custom_stm.h`, and its pairing `case`s duplicate ours in `BLUE_EVT`; move ours out when switching).
- Bootloader / OTA. **Decision pending:** what sends a brain update from the phone. ANCS and the clock need no
  app, but a BLE firmware upload does: our own iOS app, or a general-purpose BLE tool from the App Store (clunkier,
  nothing to write). SWD works on the bench, but the brain is sealed on the bike. Decide before designing the BLE
  update service.

## Placeholders to confirm

- Tyre circumference default 2040 mm (measure).
- Oil hot threshold default 130 °C (confirm for the air-cooled engine).
- Maintenance defaults (`app/storage/maint_items.h`): oil + filter 3000 mi, chain 500 mi, valves 6000 mi, plugs 6000 mi.
  Typical values; check the CB750K service manual.
- Oil temperature curve uses only the 5 AEM points in HANDOFF.md; add the full table for better accuracy below 60 °C.
