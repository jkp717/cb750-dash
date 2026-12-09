# CLAUDE.md — cb750-dash

Custom gauge system for a Honda CB750K: a **brain** board (STM32WB1MMC = STM32WB15 module, BLE) under
the bike reads the bike's signals and sends them over CAN to a **gauge** (schematic in progress). The brain
also talks to an iPhone (ANCS notifications, CTS clock).

## Rules

- **Commit and push** finished work without asking, unless told otherwise. Never commit on a dirty
  state you don't understand; check `git status` first.
- **This repo is public.** Never commit datasheets, the enclosure zip (`Enclousure_*.zip`),
  `clock_config_screenshot.png`, secrets, or personal data (names, emails, addresses).
- **Hardware decisions:** ask before changing anything already decided. The KiCad files are the
  source of truth; docs summarise them.
- **CAN protocol:** change `firmware/docs/can_protocol.md` and `firmware/app/can/can_msgs.*` together.
- **CubeMX code:** edit generated files only inside `USER CODE BEGIN/END` blocks. Pin, clock and
  peripheral changes go in the `.ioc` (tell the user the setting) and `firmware/docs/cubemx_checklist.md`.
- `app/` stays hardware-independent (only `app/port.h`) and host-testable; update `firmware/tests/`
  when logic changes.
- An embedded-C subagent is available: `.claude/agents/stm32-embedded-c.md`.

## Where things are

| Path | What |
|---|---|
| `hardware/brain_revA/HANDOFF.md` | Design decisions, MCU pin map (section 7), input behaviour (section 9), open items |
| `hardware/brain_revA/WIRING.md` | J1 bike harness / J2 gauge wiring, grounding |
| `hardware/gauge_revA/` | Gauge board Rev A: KiCad project (draft; power, MCU + flash, display and CAN sheets drawn). `README.md`: decisions, LED ring plan, schematic notes, open items. `display_DLC-T2.8CHR1.md`: display dimensions, pinout, init sequence. `concepts/`: face renders. `tools/`: MCU pin check, schematic generator |
| `firmware/README.md` | Firmware layout, module list, not-done list, placeholders |
| `firmware/cb750_brain/` | STM32CubeIDE project (`cb750_brain.ioc`) |
| `firmware/app/` | Hand-written modules (drivers, inputs, storage, logic, BLE, CAN) |
| `firmware/bringup/` | Bring-up firmware (`Debug_Bringup` configuration, symbol `BRINGUP`) and `CHECKLIST.md` |
| `firmware/tests/` | Host unit tests with a fake port |
| `firmware/docs/` | `can_protocol.md`, `cubemx_checklist.md` |

## Build and test

- **Desktop:** STM32CubeIDE (GCC 14.3), working copy `C:\dev\cb750-dash`. The laptop has no firmware toolchain; KiCad 10.0.8 is installed there. Desktop KiCad 10.0.8: `F:\KiCad`
  (`F:\KiCad\bin\kicad-cli.exe` for ERC, netlist and BOM export).
- **Firmware:** build `cb750_brain` Debug in CubeIDE. Headless (close the GUI workspace first, or use a
  separate `-data` folder). CubeIDE 2.3.0 is installed in `F:\ST\STM32CubeIDE\STM32CubeIDE_2.3.0\STM32CubeIDE\`:
  ```
  F:\ST\STM32CubeIDE\STM32CubeIDE_2.3.0\STM32CubeIDE\stm32cubeidec.exe --launcher.suppressErrors -nosplash -application org.eclipse.cdt.managedbuilder.core.headlessbuild -data C:\dev\cubeide-ws -import C:\dev\cb750-dash\firmware\cb750_brain -build cb750_brain/Debug
  ```
- **Budgets:** CPU1 flash 138 KB (0x08000000–0x080227FF; BLE stack `stm32wb1x_BLE_Stack_full_fw.bin`
  at 0x08022800), RAM 12 KB. Report the size line (`text data bss`) after builds.
- **Host tests:** `make -C firmware/tests SAN=` (MinGW; drop `SAN=` on Linux/macOS for sanitizers).
  Desktop: WinLibs GCC 16.2 (winget `BrechtSanders.WinLibs.POSIX.UCRT`, user install) in
  `%LOCALAPPDATA%\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64in`;
  put it on PATH and use `mingw32-make` instead of `make`.

## Status (update as things change)

- No board yet. All firmware is written but **not run on hardware**.
- Debug builds clean with the BLE glue and SMPS on (2026-12-07: 0 errors, 0 warnings; text 87432,
  data 2409, bss 5043).
- Host tests pass (2026-12-07: 363 checks, 0 failed, no compiler warnings).
- `Debug_Bringup` configuration builds clean (2026-12-07: text 79984, data 2409, bss 5811).
- P2P Server demo service stays until the brain has its own GATT service (see `firmware/README.md`, BLE
  leftovers: disabling it alone in CubeMX deletes `app_ble.c`).
- At first board: install the BLE stack, check SFSA = 0x45, then follow `firmware/bringup/CHECKLIST.md`.
- Open decisions: OTA/phone-app approach; harness connector type (sealed Deutsch DTM vs. unsealed
  2.8 mm); AUX pin use (ignition sense vs. oil pressure sensor); VBAT backup cell for Rev B.
