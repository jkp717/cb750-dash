# Brain Rev A — bring-up checklist

Work through this list in order on each new board. Use one copy of the table at the end per board and fill it in
as you go.
Pins and test points are from `hardware/brain_revA/WIRING.md` and `HANDOFF.md` sections 6 and 9:
- J1 = harness pigtail, J2 = gauge pigtail, J3 = SWD (Tag-Connect TC2030).
- TP1 VIN_RP, TP2 +5V, TP3 +3V3, TP4/TP12 GND, TP5 UART_TX, TP10 CANH, TP11 CANL.

## What you need

- A bench supply with current limit, 0–16 V.
- A multimeter.
- An ST-LINK and a **TC2030-IDC** cable.
- A 3.3 V USB-serial adapter. Only its RX and GND are used.
- A signal generator (square wave). For RPM you also need a way to switch 12 V on and off (see step 7).
- Resistors for the oil-temperature input: 1.33 k, 710 Ω and 2.7 k (any 1 % parts close to these).
- Optional:
  - A USB-CAN adapter that does 500 kbps classic CAN.
  - A phone with **nRF Connect** (or any BLE scanner).

## 1. Before power (board unpowered)

Net names are the schematic's.

**Inspect** (a loupe helps):
- [ ] No solder bridges on U2 (LMR36006, VQFN-HR: the riskiest part, check between its pads and the exposed pads),
  U12 (74LVC14, TSSOP), U5 (MCP2518FD), U1 (LM74700, SOT-23-6) and U3 (AP2112K).
- [ ] U4 (module, LGA): pads can't be seen, so look for solder balls squeezed out at the edges. Pin 1 the right way.
- [ ] Polarity: C4 330 µF (stripe = −), D1 SMA6F24A (unidirectional, cathode band toward F1 / VIN_F), D15 zener,
  LEDs D2 and D5, Q1 tab. D3 is bidirectional (no polarity).
- [ ] No pigtail strands bridging neighbouring J1 or J2 pads.

**Where the points are.** A circle marks each pad used below. J1 pad numbers are next to each pad. The bottom view
is seen from below, so it's mirrored: J1 is on the right.

![Top: power and connector probe points](img/power_top.jpg)

![Bottom: power and connector probe points](img/power_bottom.jpg)

**Rails to GND** (resistance, black on TP4). The big capacitors make readings climb for a few seconds: climbing is
fine, a reading that stays below ~10 Ω is a short.

| Measure | Net | Expect |
|---|---|---|
| J1-1 to GND | VIGN_IN | High, climbing past 1 kΩ (C4 charges through Q1's body diode) |
| TP1 to GND | VIN_RP | As J1-1 |
| C4 + to GND | VIN_FILT | As J1-1 |
| L2 pad on U2's side to GND | U2 switch node | Not a short |
| TP2 to GND | +5V | Hundreds of Ω or more, climbing |
| TP3 to GND | +3V3 | Lowest of the rails (about 10 ICs), but well above 10 Ω and steady or climbing |
| J1-12 to GND | SENS_5V | As +5V (through the F2 PTC) |
| J2-1 to GND | GAUGE_12V | Open (only D3 on it) |

- [ ] All rails as in the table.

**Rail to rail** (a bridge between rails doesn't show to GND). None should read near 0 Ω:
- [ ] TP1 to TP2 (VIN_RP to 5 V).
- [ ] TP2 to TP3 (5 V to 3.3 V). A short here puts 5 V on every 3.3 V chip.
- [ ] C4 + to the U2 switch node (U2 VIN to SW).
- [ ] J1-1 to TP2 and J1-1 to TP3.

**Paths that should conduct:**

| Measure | Expect |
|---|---|
| J1-1 to J2-1 | ~0 Ω (F3) |
| J1-1 to TP1, diode mode, red on J1-1 | ~0.4–0.6 V (Q1 body diode); reversed: OL or climbing |
| J1-2, J1-9, J2-2, TP4, TP12 to each other | ~0 Ω (all GND) |
| TP10 to TP11 (CANH to CANL) | ~120 Ω (2 × 60.4 Ω split termination) |
| TP10 and TP11 to GND | High (kΩ or more) |

- [ ] All paths as in the table.

**Normal readings that look like faults:**
- J1-1 to GND in diode mode with red on GND: ~0.7 V. That is D1 (TVS) conducting forward.
- Any rail with red on GND, black on the rail: 0.4–0.7 V from the chips' ESD diodes.

**Neighbouring J1 pads:**
- [ ] Each pair of neighbouring pads (1–2, 2–3, … and across the two rows) reads high, especially J1-3 (RPM+) to
  its neighbours.

**U4 (module) pads.** The LGA pads can't be seen, but every connected signal pad reaches a part pin or test point.
Top = U4's side, bottom = the far side. To find which end of a passive is the net, click its pad in the KiCad PCB
editor and press `` ` `` (highlight net).

| Pad | Pin | Net | Probe at |
|---|---|---|---|
| 6, 7 | ANT_IN/OUT | RF | R11 (0402, top, next to U4). R11 joins them: don't test between them |
| 9 | PA4 | CAN_CS | U5 pin 13 (top), R20 |
| 10 | PA8 | TURN_L_N | U12 pin 8 (top) |
| 11 | PA1 | RPM | U10 pin 4 (top), R31, C37 (bottom) |
| 12 | PA6 | SPI_MISO | U6 pin 2, U7 pin 2 (top), U5 pin 12 |
| 13 | PA2 | AUX_IO | R7, C17 (bottom), D16 pin 3 (top) |
| 14 | PB8 | HIBEAM_N | U12 pin 6 |
| 16, 18, 20 | VDDA, VBAT, VDD | +3V3 | TP3 (bottom) |
| 22 | BOOT0 | BOOT0 | TP9 (bottom), R10 |
| 23 | NRST | NRST | J3 pad 3, C23 (bottom, under U4) |
| 25 | PB7 | TURN_R_N | U12 pin 10 |
| 26 | PB5 | FLASH_CS | U7 pin 1, R14 (bottom) |
| 27 | PB6 | UART_TX | TP5 (top, next to U4) |
| 28 | PA3 | OILT_SENSE | R45, C46, D13 pin 3 (bottom) |
| 29 | PA7 | SPI_MOSI | U6 pin 5, U7 pin 5, U5 pin 11 |
| 30 | PA12 | CAN_INT | U5 pin 4, R21 (bottom) |
| 32 | PA11 | OIL_LOW | U12 pin 4 |
| 33 | PB4 | FRAM_CS | U6 pin 1, R13 (bottom) |
| 34 | PA14 | SWCLK | J3 pad 4 (bottom) |
| 35 | PA13 | SWDIO | J3 pad 2 (bottom) |
| 36 | PA10 | NEUTRAL | U12 pin 2 |
| 37 | PA0 | SPEED_N | U12 pin 12 |
| 38 | PA9 | VIN_SENSE | R5, R6, C16 (bottom, far left) |
| 39 | PA5 | SPI_SCK | U6 pin 6, U7 pin 6, U5 pin 10 |
| 41 | PB0 | STATUS_LED | R12 (bottom), C24 (0402, top, under U4) |
| 40, 42 | PB1, PB2 | not connected | Nothing to probe; a bridge to a neighbour is harmless |

All other pads (1–5, 8, 15, 17, 19, 21, 24, 31, 43–77) are GND.

On the images, one probe point is shown per pad per side, and the circle marks the end of a passive that's on the
net. Pads 22, 23, 34, 35, 28 and 38 can only be reached from the bottom.

![Top: U4 probe points](img/u4_top.jpg)

![Bottom: U4 probe points](img/u4_bottom.jpg)

Bridges join only neighbouring pads (0.5 mm pitch around the edge). Resistance mode: **below ~10 Ω is a bridge**.
Two nets that both have 10 k pull-ups read about 20 kΩ between them, which is fine.
- [ ] Signal to signal, left edge: 9–10, 10–11, 11–12, 12–13, 13–14.
- [ ] Bottom edge: 22–23, 25–26, 26–27, 27–28, 28–29, 29–30.
- [ ] Right edge: 32–33, 33–34, 34–35, 35–36, 36–37, 37–38, 38–39, 39–41.
- [ ] Every signal probe point to GND (TP4). Not shorts: BOOT0 ~10 kΩ (R10), VIN_SENSE ~22 kΩ (R6), NRST climbs
  (C23).
- [ ] Every signal probe point to +3V3 (TP3), especially pads 13 and 14 next to the 3V3 pads. Not shorts:
  OILT_SENSE ~1 kΩ (R44), the CS lines, CAN_INT and RPM ~10 kΩ (pull-ups).

Open pads: diode mode, **red on GND (TP4)**, black on the probe point. A soldered pad shows the MCU's ESD diode,
~0.5–0.7 V; OL or much higher means open. This only proves the U4 joint where U4 is the only chip on the net:
- [ ] TP5 (UART_TX), J3 pads 2, 3, 4 (SWDIO, NRST, SWCLK), TP9 (BOOT0; R10 in parallel may shift it a little, compare).

The other nets also have U5, U6, U7, U10, U12 or a BAT54S on them, so a meter can't tell. The firmware proves
them; a pad that's open shows up as one check or input that doesn't respond, and that tells you which pad to reflow:

| Pads | Proven by |
|---|---|
| VDD, GND, 34, 35, 23 | SWD connects (step 3) |
| 16 VDDA | Check 2 |
| 38 VIN_SENSE | Check 3 |
| 39, 12, 29, 33 (SPI, FRAM_CS) | Check 4 |
| 26 FLASH_CS | Check 5 |
| 9 CAN_CS | Check 6 |
| 30 CAN_INT | Check 7 |
| 27 UART_TX | The report appears |
| 41 STATUS_LED | LED on or blinking |
| 6, 7 RF | Check 9 (BLE) |
| 36, 32, 14, 10, 25, 37, 11, 28, 13 | Live monitor, steps 6–8 |
| 22 BOOT0 | Diode test above, and the board boots the firmware on every reset and power cycle (an open BOOT0 tends to drop it into the ROM bootloader now and then) |

## 2. First power (no firmware)

ST-LINK, J2 and all inputs disconnected.

- [ ] Bench supply at 0 V with a **50 mA** current limit, + to J1-1 and − to J1-2.
- [ ] Raise the voltage in steps (3, 6, 9, 12 V), watching the current. It may sit at the limit for a moment after
  each step while C4 charges. If it **stays** at the limit, switch off and go back to step 1. 5 V and 3.3 V appear
  once the buck starts, roughly 4–6 V in.
- [ ] At 12.0 V the current settles out of current limit. Record it. Expect roughly **5–20 mA** (an estimate from
  the parts: blank MCU, MCP2518FD oscillator, transceiver, D2). Near 50 mA is suspicious.
- [ ] Measure with black on TP4:

| Point | Expect |
|---|---|
| TP1 VIN_RP | Supply minus 0.0–0.1 V. ~0.5 V lower means the LM74700 isn't turning Q1 on (body diode only) |
| TP2 +5V | 5.00 V ± 0.1 V |
| TP3 +3V3 | 3.30 V ± 0.05 V |
| TP8 PG_5V | High (~5 V, buck power-good) |
| J1-12 SENS_5V | ~5.0 V |
| J2-1 GAUGE_12V | Equal to the supply |
| D2 power LED | On |

- [ ] After about a minute nothing is warm: U1/Q1, U2, L2, U3, U4. Check by finger, or with a thermal camera if you
  have one.
- [ ] Sweep the supply 9 → 15 V: 5 V and 3.3 V stay steady and the current stays low.
- [ ] Raise the current limit to 200 mA for the remaining steps.

Don't test reverse polarity: D1 sits before the ideal diode, so reverse voltage just conducts through D1 until F1
trips. It tells you nothing new and stresses D1. Don't put 12 V on any input before step 6.

## 3. SWD and the BLE stack (one time per board)

CPU2 (the radio core) needs ST's BLE stack before any firmware can use BLE. It goes in once per board, over SWD, with
STM32CubeProgrammer. Background: `../docs/cubemx_checklist.md`, "CPU2 wireless stack".

> **Two traps (both hit on the first board):**
> - **Start FUS and Read FUS infos leave CPU2 running FUS**, and it stays in FUS across resets and power cycles.
>   The firmware then never starts BLE (check 9 fails, no other error). Always finish this step with
>   **Start Wireless Stack**, and don't click Start FUS or Read FUS infos after it.
> - **Every FUS operation over SWD (Start FUS, Read FUS infos, Firmware Upgrade, Start Wireless Stack) loads
>   the programmer's own helper ("FUS Operator") into CPU1 flash at 0x08000000**, over the start of whatever
>   firmware is there. The board then shows no LED and no UART output. Do all FUS work first, then flash the
>   firmware (step 4). The BLE stack and option bytes aren't touched.

**Before you start:**
- **STM32CubeProgrammer 2.20.0 or newer** (Help → About). Older versions may fail to upgrade FUS or install the
  V1.25.0 stack, or show STACK Version as `------`.
- The binaries come with the CubeWB **V1.25.0** package that CubeMX/CubeIDE downloads:
  `%USERPROFILE%\STM32Cube\Repository\STM32Cube_FW_WB_V1.25.0\Projects\STM32WB_Copro_Wireless_Binaries\STM32WB1x\`.
  Don't use an older package (the V1.16.0 one has no FUS file and a stack at a different address). The addresses
  below come from that folder's `Release_Notes.html`, column "stm32wb1x(320K)".

**Connect:**
- [ ] ST-LINK on J3. In STM32CubeProgrammer pick **ST-LINK**, Port **SWD**, Mode **Under reset**, Reset mode
  **Hardware reset** (try Core reset if it won't connect). Click **Connect**. The target reads about 3.3 V and the
  device shows as STM32WB1x.

**FUS (the installer on CPU2):**
- [ ] Open **Firmware Upgrade Services** (left toolbar). Click **Start FUS**, then **Read FUS infos**.
- [ ] If FUS Version is **v1.x**: File path `stm32wb1x_FUS_fw.bin`, Start address **0x08040000**. Tick
  **Verify download**, leave **First install** unticked. Click **Firmware Upgrade** and wait (the connection may
  drop). Reconnect under reset, **Start FUS**, **Read FUS infos**: it must now read **v2.2.0**. The full stack only
  installs on FUS v2.
- [ ] FUS Version: ________ (after any upgrade)

The default address the tool fills in (0x080D0000) is for the 1 MB STM32WB55; it doesn't exist on this 320 KB
part. Always type the address from the release notes. "FUS Operator" is the programmer's own version, not the
chip's.

**BLE stack:**
- [ ] If **Read FUS infos** shows a STACK Version already installed, click **Delete Firmware** first.
  0x08022800 assumes a fresh part (SFSA = 0x8C); for any other case see the address rule in `Release_Notes.html`.
- [ ] File path `stm32wb1x_BLE_Stack_full_fw.bin` (**full**, not `full_extended` or `light`: the light stack has
  no GATT client, so no ANCS/CTS). Start address **0x08022800**. Tick **Verify download** and **Start stack after
  upgrade**. Leave **First install** and **Anti-Rollback** unticked. Click **Firmware Upgrade** and wait for
  success.

**Option bytes** (read only; change nothing except the boot bits below if needed):
- [ ] Open **Option Bytes** (left toolbar), click **Read**.
- [ ] **SFSA = 0x45** (0x08000000 + 0x45 × 2 KB = 0x08022800). FUS sets this when it accepts the stack, so it's the
  proof the install worked. If STACK Version still reads `------`, that's the programmer's display, not the chip.
  If SFSA isn't 0x45, change `FLASH LENGTH` in `../cb750_brain/STM32WB1MMCHX_FLASH.ld` to SFSA × 2 KB. You can't
  write SFSA yourself; only CPU2 can.
- [ ] **RDP = 0xAA** (level 0, no read protection).
- [ ] Boot: **nSWBOOT0 ticked** (the BOOT0 pin decides; R10 holds it low, so the chip boots from flash). If
  nSWBOOT0 is unticked, **nBOOT0 must be ticked**, or the board boots into the ROM bootloader and the firmware never
  runs. Either fix it by ticking nSWBOOT0 (factory setting) and clicking **Apply**.
- [ ] SFSA: ________ nSWBOOT0 / nBOOT0: ____ / ____

Don't change RDP or the security option bytes: some settings on this part can't be undone.

**Start the stack (last FUS action):**
- [ ] Back in **Firmware Upgrade Services**, click **Start Wireless Stack** and wait for success. From here on,
  don't click Start FUS or Read FUS infos (they put CPU2 back in FUS).
- [ ] **Disconnect** STM32CubeProgrammer: only one program can use the ST-LINK at a time.

Check 9 (BLE) in step 4 is the real test that the stack runs. If it fails with "not advertising after 5 s" and
nothing else, CPU2 is most likely still in FUS: repeat **Start Wireless Stack**, then flash the firmware again
(step 4), since that operation overwrote it.

## 4. Flash the bring-up firmware and read the report

The bring-up firmware is the normal `cb750_brain` project built with the preprocessor symbol **`BRINGUP`**. The
symbol swaps the application for the checks in `bringup.c` (details in `README.md` in this folder). The project
already has a build configuration, **`Debug_Bringup`**, with the symbol set.

**Get the latest code:**
- [ ] In a terminal: `cd C:\dev\cb750-dash`, `git pull`. `git status` should say "up to date with 'origin/main'"
  and show no changes under `firmware/`.
- [ ] In CubeIDE, right-click **cb750_brain → Properties → Resource**: Location must be
  `C:\dev\cb750-dash\firmware\cb750_brain` (not another copy). Close, then right-click the project → **Refresh**
  (F5).

**Check the BRINGUP symbol:**
- [ ] Right-click **cb750_brain → Properties → C/C++ Build → Settings**. Set **Configuration** (top of the
  dialog) to **Debug_Bringup**.
- [ ] **Tool Settings → MCU/MPU GCC Compiler → Preprocessor → Define symbols (-D)** lists `BRINGUP` along with
  `DEBUG`, `USE_HAL_DRIVER` and `STM32WB1Mxx`. Click **Apply and Close**.
- [ ] Switch the Configuration drop-down to **Debug** and check that `BRINGUP` is **not** listed there. The
  normal firmware must never have it.

If `Debug_Bringup` is missing (for example the project was re-imported without its `.cproject`), recreate it:
**Project → Build Configurations → Manage → New**, name it **Debug_Bringup**, "Copy settings from: Existing
configuration: Debug", then add `BRINGUP` with the **+** icon in Define symbols as above. Don't name it
`BRINGUP`: Eclipse refuses because the output folder would clash with the `bringup` source folder.

**Build:**
- [ ] Click the arrow next to the hammer and choose **Debug_Bringup** (this also makes it the active
  configuration).
- [ ] **Project → Clean** (this project only), then build. The Console ends with **0 errors** and a size line
  (`text data bss`), and the file `Debug_Bringup/cb750_brain.elf` exists. `text` + `data` must stay under 138 KB
  (141,312 bytes; the CPU2 stack starts above that).
- [ ] Size line: text ________ data ________ bss ________

**Flash** (either way works; don't use full chip erase in either, it's not needed):

*From CubeIDE (also lets you debug):*
- [ ] **Run → Debug Configurations**. Select (or create, with right-click on **STM32 C/C++ Application → New**) a
  configuration for cb750_brain:
  - **Main** tab: C/C++ Application `Debug_Bringup/cb750_brain.elf`, Build configuration **Debug_Bringup**.
  - **Debugger** tab: Debug probe **ST-LINK (ST-LINK GDB server)**, Interface **SWD**, Reset behaviour
    **Connect under reset**.
  - Name it `cb750_brain Debug_Bringup` so it's not confused with the normal one.
- [ ] Click **Debug**. CubeIDE programs the board and stops at `main()`. Press **Resume** (F8) to run. To leave the
  firmware running without the debugger, click **Terminate** and power cycle the board, or use **Run** instead of
  **Debug** in the same dialog.

*From STM32CubeProgrammer:*
- [ ] Connect (as in step 3), open **Erasing & Programming** (left toolbar). File path:
  `C:\dev\cb750-dash\firmware\cb750_brain\Debug_Bringup\cb750_brain.elf` (an .elf carries its own address, so
  leave Start address as it is). Tick **Verify programming** and **Run after programming**. Click **Start
  Programming**, then **Disconnect**.

Programming only erases the CPU1 sectors it writes. The BLE stack above 0x08022800 is protected by SFSA and stays
installed.

**Run:**
- [ ] Wire the USB-serial adapter: its RX to **TP5** and its GND to TP4. Open a terminal (PuTTY, Tera Term, or the
  CubeIDE terminal) on the adapter's COM port at **115200 8N1**.
- [ ] Reset (power cycle or the ST-LINK reset). Checks 1-8 print at once; check 9 (BLE) and the RESULT line follow
  within a few seconds, then the live monitor starts. The first line shows the build time: it should match your
  build.

When bring-up is done, flash the normal firmware the same way with the **Debug** configuration
(`Debug/cb750_brain.elf`).

Example report:

```
cb750 brain bring-up v1, built Dec  5 2026 10:00:00

==== cb750 brain bring-up v1 ====
  [PASS] Clocks    HSE ok, LSE ok 32768.004 Hz (+0 ppm)
  [PASS] VDDA 3V3  3301 mV (limits 3200-3400)
  [PASS] VIN       11968 mV (limits 9000-16000) - compare with a meter at J1
  ...
  [....] BLE       waiting for the stack to start advertising
  [PASS] BLE       advertising (look for CB750 in nRF Connect)
RESULT: PASS (1 warning). LED on.
```

What each check means, with its LED blink code (the LED blinks this many times if it's the first failure):

| # | Check | Pass when | If it fails, look at |
|---|---|---|---|
| 1 | Clocks | Both crystals run; the 32.768 kHz crystal is within ±500 ppm | 32 MHz HSE and 32.768 kHz LSE crystals and their load caps, CubeMX RCC settings |
| 2 | VDDA 3V3 | 3.20–3.40 V, measured inside the MCU | AP2112K, TP3 with a meter. "ADC read failed" on checks 2 and 3: ADC calibration didn't finish; the ADC clock must be synchronous PCLK/4 (`../docs/cubemx_checklist.md`, ADC1) |
| 3 | VIN | 9–16 V. **Also check it against your meter at J1-1: within ±0.2 V.** | 100 k / 22 k divider and its 100 nF cap, PA9 |
| 4 | FRAM | ID correct; write, read back and restore at 0x7F00–0x7FFF | FM25V02A FRAM, PB4 chip select, SPI1 lines (PA5/PA6/PA7) |
| 5 | Flash | JEDEC ID correct; erase, program and read back the last 4 KB sector (reserved for this test, left erased) | W25Q128, PB5 chip select |
| 6 | CAN ctrl | MCP2518FD reset, 40 MHz oscillator ready, SPI register test, RAM init, internal loopback frame | 40 MHz crystal, PA4 chip select, U5 supply. The log line says which stage failed. |
| 7 | CAN INT | nINT (PA12) goes low when the loopback frame arrives | PA12 trace and its 10 k pull-up |
| 8 | CAN bus | Test frame 0x150 is acknowledged (transmit error count stays 0). **WARN (not FAIL) when nothing else is on the bus.** | Transceiver, J2-3/4, termination, see step 8 |
| 9 | BLE | The wireless stack starts and advertises (as **CB750**, the normal name) within 5 s of the other checks finishing. The LED blinks at 1 Hz while it waits. | CPU2 stack installed **and started** (step 3, "Start Wireless Stack"; CPU2 left in FUS fails this check silently), RF parts near U4 |

- [ ] All checks PASS. CAN bus may show WARN if no adapter is connected yet.
- [ ] VIN in the report is within ±0.2 V of the meter reading at J1-1. Repeat at 13.5 V and 14.5 V.
- [ ] LED: solid on means pass; N blinks then a pause means check N failed first.

## 5. Live monitor

Four times a second the firmware prints one line:

```
VIN 12.61V VDDA 3.30V OILT OPEN AUX 0.00V | N0 OIL0 HI0 L0 R0 INT0 | SPD 0.00Hz #0 RPM 0.00Hz #0
```

`N` (neutral), `OIL` (oil pressure low), `HI` (high beam), `L` and `R` (turn signals) and `INT` show **1 when
active**, already corrected for the inverting buffers. `SPD` and `RPM` show the input frequency and the number of
edges counted since reset. Every 5 s it also prints the CAN error counters (`CAN TEC n REC n`).

## 6. Switch and lamp inputs

GND is J1-2 or J1-9 (net `GND`). +12 V is the bench supply's positive output.

| Pin | Net | Do this | Expect |
|---|---|---|---|
| J1-5 | `NEUTRAL_IN` (neutral switch) | Open | `N0` |
| J1-5 | `NEUTRAL_IN` | To GND | `N1` |
| J1-13 | `OILP_IN` (oil pressure switch) | Open | `OIL0` |
| J1-13 | `OILP_IN` | To GND | `OIL1` |
| J1-6 | `HIBEAM_IN` (high beam) | To +12 V | `HI1` (back to `HI0` when removed) |
| J1-14 | `TURNL_IN` (turn L) | To +12 V | `L1` |
| J1-7 | `TURNR_IN` (turn R) | To +12 V | `R1` |
| J1-6 / 14 / 7 | `HIBEAM_IN` / `TURNL_IN` / `TURNR_IN` | At 9 V and 15 V | Still reads 1 (the bike's voltage range) |
| J1-14 and J1-7 | `TURNL_IN`, `TURNR_IN` | Switched at ~1.5 Hz | `L` / `R` follow the flashing |

- [ ] All of the above, and **no other input changes** when one is switched (that would mean a short between
  adjacent pins).

## 7. Speed and RPM inputs

Speed (J1-4). The input has a 4.7 k pull-up to the sensor 5 V supply; the sensor pulls it to ground.
- [ ] J1-12 measures 5.0 V. This is the sensor supply, through a 100 mA PTC.
- [ ] Signal generator square wave 0–5 V into J1-4 (or an open-collector output to GND):

| Frequency | Expect `SPD` | Equivalent road speed (2040 mm tyre) |
|---|---|---|
| 10 Hz | 10.00 Hz | 1 magnet: 46 mph · 8 magnets: 5.7 mph |
| 100 Hz | 100.00 Hz | 8 magnets: 57 mph |
| 500 Hz | 500.00 Hz | 8 magnets: 285 mph (beyond anything real) |

- [ ] The `#` count goes up by exactly one per pulse. Check with single pulses, or a burst of a known count.
- [ ] With the Hall sensor itself connected: pass a magnet by it and the count goes up by one each time.
  Try both magnet poles; only one triggers it.

RPM (J1-3 = coil negative, J1-11 = its ground). This input drives an opto LED and needs roughly 12 V pulses.
- [ ] Switch 12 V on and off into J1-3, with J1-11 to GND (for example a logic-level MOSFET or relay driven by the
  signal generator):

| Frequency | Expect `RPM` | Engine speed (1 pulse/rev) |
|---|---|---|
| 16.7 Hz | 16.67 Hz | 1000 rpm |
| 100 Hz | 100.00 Hz | 6000 rpm |
| 167 Hz | 166.67 Hz | 10000 rpm |

- [ ] The count goes up by one per pulse at each frequency (no doubles from ringing).

## 8. Analog inputs

Oil temperature (J1-15 to GND). With nothing connected it should read `OILT OPEN`.

| Resistor J1-15 to GND | Expect |
|---|---|
| none | `OPEN` |
| 2.7 k | ~2700R, about 60 °C |
| 1.33 k | ~1330R, about 80 °C |
| 710 Ω | ~710R, about 100 °C |
| wire (0 Ω) | `SHORT` |

AUX (J1-10).
- [ ] 0 V → `AUX 0.00V`.
- [ ] 1.65 V → about 1.65 V.
- [ ] 3.3 V → about 3.30 V.
- [ ] 12 V → clamps at about 3.3 V. It's protected, and nothing should get warm.

VIN.
- [ ] Sweep the supply 9 → 15 V. `VIN` follows the meter within ±0.2 V.
- [ ] Below about 6 V the board browns out cleanly.
- [ ] When the supply comes back up, the report prints again and the board restarts normally.

## 9. CAN bus

The brain is one terminated end of the bus, so the adapter (or the gauge) must provide the other 120 Ω.
- [ ] Unpowered: resistance between TP10 (CANH) and TP11 (CANL) is about 120 Ω with the board alone, and about
  60 Ω with the adapter's termination switched on.
- [ ] USB-CAN adapter on J2-3 (CANH) and J2-4 (CANL), with GND to J2-2, at **500 kbps, classic CAN**.
- [ ] The adapter sees ID **0x150** once a second. The last byte counts up.
- [ ] The log line `CAN TEC 0 REC 0` stays at 0. With no adapter connected, TEC climbs and the board reports
  error-passive. That's normal.
- [ ] Send a frame from the adapter with an ID in **0x120–0x13F** (the brain's receive filter), e.g. 0x120 with
  8 bytes. The log prints `CAN RX 0x120 [8] …`.
- [ ] Reset with the adapter connected: check 8 (CAN bus) now reports PASS.

## 10. BLE

- [ ] nRF Connect (or another BLE scanner) lists **CB750**.
- [ ] The signal reads around −50 to −70 dBm at 1 m.
- [ ] Repeat with the board inside the enclosure.

## 11. Done

- [ ] Flash the normal firmware.
- [ ] Note any rework in the board record below.

---

## Board record

| Item | Board 1 | Board 2 |
|---|---|---|
| Date / serial | | |
| Idle current at 12 V (no firmware) | | |
| TP1 / TP2 / TP3 | | |
| Report: all PASS? (list WARN/FAIL) | | |
| LSE error (ppm) | | |
| VIN reported vs meter at 12.0 / 13.5 / 14.5 V | | |
| Inputs N / OIL / HI / L / R | | |
| SPD 10 / 100 / 500 Hz | | |
| RPM 16.7 / 100 / 167 Hz | | |
| OILT 2.7k / 1.33k / 710 | | |
| AUX 1.65 V | | |
| CAN: 0x150 seen, RX printed, TEC 0 | | |
| BLE visible, RSSI at 1 m | | |
| Rework / notes | | |
