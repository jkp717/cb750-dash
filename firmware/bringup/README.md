# Bring-up firmware

A separate build of the brain firmware that checks a freshly assembled board.

It runs nine automatic checks: clocks, 3.3 V, VIN, FRAM, flash, the CAN controller, its interrupt line, the CAN bus
and BLE. Then it prints a live monitor of every input over the UART (TP5, 115200 8N1). The status LED shows the
result:
- **On:** all checks passed.
- **N blinks then a pause:** check N failed.

The step-by-step procedure and expected readings are in **[CHECKLIST.md](CHECKLIST.md)**.

## Files

| File | What |
|---|---|
| `bringup.c/.h` | The checks, the report, the LED codes and the live monitor. Portable: uses `app/port.h`, the app drivers and `bringup_hw.h`. |
| `bringup_hw.h` | Extra board hooks the bring-up needs: LED, clock status and LSE measurement, ADC pass, raw pin levels, TIM2 counter, BLE stack state, and the `main.c` glue. |
| `CHECKLIST.md` | Bring-up procedure and board record. |
| `img/` | Probe-point maps used in `CHECKLIST.md` step 1, made by `img/make_probe_maps.py` from KiCad renders (instructions at the top of the script). Re-run it if the PCB changes. |

The portable part is covered by the host tests (`make -C ../tests`). They use emulated FRAM, flash and CAN
loopback, plus a fake `bringup_hw`.

## How it is built

One preprocessor symbol, `BRINGUP`, switches the whole project:

| File | Normal build | `BRINGUP` build |
|---|---|---|
| `../cb750_brain/Core/Src/app_main.c` | the application | empty |
| `../cb750_brain/Core/Src/bringup_hw_stm32.c` | empty | `bringup_hw.h` on the HAL, the `main.c` glue, the TIM2 capture callback |
| `bringup.c` | empty | the checks and the monitor |
| `main.c` | `app_main_init()` / `app_main_poll()` | `bringup_board_start()` / `bringup_board_poll()` |

`bringup/` is already linked into the CubeIDE project (like `app/`), and the `main.c` hooks are in place.

Order at start-up: checks 1-8 run in `bringup_board_start()` before `MX_APPE_Init()`. The BLE stack only starts
once the main loop runs the ST sequencer, so check 9 is finished by `bringup_board_poll()`: it waits up to 5 s for
advertising, then prints the RESULT line and starts the live monitor.

### The Debug_Bringup build configuration

The CubeIDE project has a `Debug_Bringup` configuration (created 2026-12-07, stored in `.cproject`): a copy of
`Debug` with `BRINGUP` added to **MCU GCC Compiler → Preprocessor → Define symbols (-D)**. Select it in the
hammer drop-down and build, then flash `Debug_Bringup/cb750_brain.elf` over SWD. The output folder is ignored
by git.

Don't name the configuration `BRINGUP`: its output folder would differ only in case from the linked source
folder `bringup`, and Eclipse refuses to create it ("A resource exists with a different case").

Headless: `-build cb750_brain/Debug_Bringup` (see the build command in the top-level `CLAUDE.md`).

## Safe on a used board

The FRAM check uses 0x7F00–0x7FFF, which is free in `app/storage/fram_map.h`, and puts the original bytes back.
The flash check uses the last 4 KB sector, which `app/storage/flash_map.h` reserves for this test, and leaves it
erased. Settings, the odometer and any stored images survive.

The CAN bus test frame uses ID 0x150, in the project's spare ID block. The loopback test runs inside the
controller and never reaches the bus.

## RAM

The app gets 12 KB of RAM (the rest belongs to the BLE stack), so the checks use small buffers: 3 × 256 B for
FRAM and 2 × 256 B for flash.
