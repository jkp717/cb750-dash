# CubeMX / STM32CubeIDE setup checklist — CB750 brain (STM32WB1MMC)

Do this on the desktop. Result: a CubeIDE project `cb750_brain` inside this repo
(`firmware/cb750_brain/`), with the `.ioc` committed. Hand-written application code
lives in `firmware/app/` and is added to the project's source/include paths.

Sources checked: DS13258 Rev 10 (STM32WB15CC), DS14096 Rev 8 (STM32WB1MMC), HANDOFF.md section 7.

---

## 0. Before starting

- [ ] Install STM32CubeIDE (current), **STM32CubeMX** (standalone; CubeIDE 2.x no longer includes it) and, in CubeMX,
  the **STM32CubeWB** firmware package (Help → Manage embedded software packages → STM32WB → newest version).
- [ ] Install **STM32CubeProgrammer** (needed for FUS + BLE stack on CPU2).
- [ ] Have a TC2030-IDC cable + ST-LINK for later (not needed to generate code).
- [ ] Run the host tests once: `make -C firmware/tests` (add `SAN=` on MinGW/MSYS2). They must pass before the app code goes into the project.

## 1. Create the project

**Do not start from an example project.** Create a new, empty project for the module in standalone
**STM32CubeMX**, then open it in CubeIDE. CubeIDE 2.x no longer has the chip setup built in; on an older CubeIDE
the settings below are the same. Why not an example: the WB15 examples are for the Nucleo board, CubeMX won't
move them onto the module cleanly, and our pins are different anyway. Turning on STM32_WPAN in section 10
generates the same BLE and sequencer code the example has.

- [ ] In CubeMX: **File → New Project** → MCU/MPU Selector → search **STM32WB1MMC** → pick the module
  (shown as STM32WB1MMCHx; the board's part is STM32WB1MMCH6TR, the TR is just tape-and-reel packaging)
  → Start Project.
- [ ] Project Manager → Project: name `cb750_brain`, location this repo's `firmware/` folder,
  **Toolchain / IDE = STM32CubeIDE**. Firmware package: the CubeWB version you installed (write it down).
- [ ] Project Manager → Code Generator: **"Generate peripheral initialization as a pair of .c/.h files per peripheral"** ON;
  "Keep user code when re-generating" ON.
- [ ] Do sections 2–10, then **Generate Code**.
- [ ] Open it in CubeIDE: **File → Open Projects from File System…** (or File → Import → General → Existing Projects
  into Workspace) → pick `firmware/cb750_brain`. Use a workspace folder **outside** the repo so CubeIDE's
  `.metadata` doesn't end up in it.
- [ ] Later changes to pins or peripherals: edit `cb750_brain.ioc` in CubeMX and regenerate; code between
  `USER CODE BEGIN/END` markers is kept.

Only if a setting is unclear or the BLE won't start: open ST's example
`Projects/NUCLEO-WB15CC/Applications/BLE/BLE_p2pServer/BLE_p2pServer.ioc` (in the CubeWB package folder) in a
second CubeMX window and compare its RCC, HSEM/IPCC/RF/RTC and STM32_WPAN settings. Look, don't copy the project.

## 2. Clocks and power (module specifics)

The Clock Configuration tab greys out any clock source or mux whose peripheral is off. Switch these on first in
**Pinout & Configuration**:
- [ ] System Core → **RCC**: High Speed Clock (HSE) = **Crystal/Ceramic Resonator**; Low Speed Clock (LSE) =
  **Crystal/Ceramic Resonator**.
- [ ] Timers → **RTC**: tick **Activate Clock Source** and **Activate Calendar** (see section 9). Until this is on,
  the RTC Clock Mux is greyed out.
- [ ] If the RF wakeup or SMPS clock muxes are grey, come back to them after STM32_WPAN and RF are on (section 10).

Then, on the Clock Configuration tab:
- [ ] **HSE 32 MHz crystal** (in the module). Not bypass. **Do not touch HSE tuning** (HSETUNE is loaded by hardware; DS14096).
- [ ] **LSE 32.768 kHz crystal** (in the module). Not bypass.
- [ ] SYSCLK = PLL from HSE → **64 MHz**. HCLK1/APB1/APB2 = 64 MHz. HCLK2 (CPU2) = 32 MHz. HCLK4/HCLKS = 32 MHz.
  (If CubeMX insists on something else for BLE, use that and note SYSCLK for the SPI/TIM math below.)
- [ ] RTC clock = LSE. RF wakeup clock = LSE. SMPS clock = HSE.
- [x] **SMPS: enabled** (DS14096 §3.1: the module's SMPS components are fixed at 4 MHz, always ON, "the only
  available configuration"; ST's own B-WB1M-WPAN1 examples leave it at 0, don't copy them). Set in
  STM32_WPAN → Configuration → Generic parameters → **CFG_USE_SMPS = Enabled**; the generated `app_conf.h`
  then has `CFG_USE_SMPS` = 1 (done 2026-12-07). The generated `Init_Smps()` sets 1.4 V, which caps RF output at
  +3.7 dBm (we use −0.15 dBm).
- [ ] VBAT: no backup supply (tied to 3V3). Leave defaults.

## 3. Debug / system

- [ ] SYS → Debug: **Serial Wire** (PA13 SWDIO, PA14 SWCLK). SWO is not available on this module.
- [ ] SYS → Timebase: keep SysTick.

## 4. Pin configuration

| Pin | Label (User Label) | CubeMX mode | Settings |
|---|---|---|---|
| PA0 | SPEED_N | TIM2_CH1 | Input capture, see section 5 |
| PA1 | RPM | TIM2_CH2 | Input capture, see section 5 |
| PA2 | AUX_IO | ADC1_IN7 | Analog (spare; leave analog for now) |
| PA3 | OILT_SENSE | ADC1_IN8 | Analog |
| PA4 | CAN_CS | GPIO_Output | Push-pull, **initial level High**, no pull, speed Medium |
| PA5 | SPI_SCK | SPI1_SCK | |
| PA6 | SPI_MISO | SPI1_MISO | |
| PA7 | SPI_MOSI | SPI1_MOSI | |
| PA8 | TURN_L_N | GPIO_EXTI8 | Rising + falling edge, no pull |
| PA9 | VIN_SENSE | **ADC1_IN4** | Analog |
| PA10 | NEUTRAL | GPIO_Input | No pull (polled) |
| PA11 | OIL_LOW | GPIO_Input | No pull (polled) |
| PA12 | CAN_INT | GPIO_EXTI12 | Falling edge, no pull (10 k external pull-up) |
| PA13 | SWDIO | SYS | |
| PA14 | SWCLK | SYS | |
| PB0 | STATUS_LED | GPIO_Output | Push-pull, initial Low, **speed Low** (RF-sensitive pin; slow toggling only) |
| PB1 | — | Analog / reset state | Do not assign (RF-sensitive) |
| PB2 | — | Analog / reset state | Do not assign (RF-sensitive) |
| PB4 | FRAM_CS | GPIO_Output | Push-pull, **initial High**, no pull, speed Medium |
| PB5 | FLASH_CS | GPIO_Output | Push-pull, **initial High**, no pull, speed Medium |
| PB6 | UART_TX | USART1_TX | See section 7 |
| PB7 | TURN_R_N | GPIO_EXTI7 | Rising + falling edge, no pull |
| PB8 | HIBEAM_N | GPIO_Input | No pull (**polled** — see note) |

Notes:
- **EXTI line clash:** PA8 and PB8 both map to EXTI8, so only one can interrupt. Turn L (PA8) gets the interrupt because
  its edges are forwarded to the gauge; high beam (PB8) is polled. Neutral and oil-low are polled too (debounced in software).
- All digital inputs are driven push-pull by the 74LVC14, so no internal pulls.
- Corrections to HANDOFF.md section 7: ADC channels are PA2 = IN7, PA3 = IN8 (as expected) but **PA9 = IN4** (not IN16).
  VREFINT = ADC1_IN13.
- Any unused pins: leave as analog (CubeMX: Project Manager → "Set all free pins as analog" ON).

## 5. TIM2 (32-bit) — speed and RPM capture

- [ ] Clock source: internal. **Prescaler 63** (64 MHz / 64 = **1 µs tick**). Counter period **0xFFFFFFFF**. Up-counting.
- [ ] CH1 (PA0, SPEED_N): Input Capture direct mode, **rising edge** (SPEED_N goes high at the magnet), prescaler DIV1,
  input filter **8** (start here; tune at bring-up).
- [ ] CH2 (PA1, RPM): Input Capture direct mode, **falling edge** (start of spark), prescaler DIV1, input filter **8**.
- [ ] NVIC: TIM2 global interrupt ON.
- (Edge blanking, timeouts and averaging are done in software.)

## 6. ADC1

- [ ] Channels: **IN4** (VIN_SENSE, PA9), **IN8** (OILT_SENSE, PA3), **IN7** (AUX_IO, PA2), **Vrefint** (IN13).
- [ ] Resolution 12-bit, right aligned. Scan mode (sequencer fully configurable), 4 conversions in the order above.
- [ ] Continuous conversion ON, DMA continuous requests ON. Overrun: data overwritten.
- [ ] Sampling time: longest available (e.g. 160.5 or 247.5 cycles) on all channels — sources are 18 k (VIN divider)
  and ~1–2 k behind 100 nF, so speed is not a concern.
- [ ] DMA: ADC1 → DMA1 channel, peripheral-to-memory, **circular**, half-word to half-word, memory increment ON.
- [ ] Analog watchdog 1 on IN4 (VIN_SENSE): leave configured with its interrupt off. Not used (no brownout save;
  the odometer is saved every 100 ms while it changes).
- [ ] Run ADC calibration in code before start (`HAL_ADCEx_Calibration_Start`).

## 7. USART1 — debug log (TX only on PB6)

There is no RX pin available (both USART1_RX options, PA10 and PB7, are used as inputs).
- [ ] Mode: **Single Wire (Half-Duplex)** — this assigns only the TX pin. Move it to **PB6** if CubeMX picks PA9.
- [ ] 115200 8N1, no flow control.
- [ ] After generation, check the MSP GPIO init for PB6 is **AF push-pull** (not open-drain); fix in the USER CODE section if needed.
  Code will call `HAL_HalfDuplex_EnableTransmitter()` once at start.
- [ ] Optional: DMA TX (USART1_TX → DMA1, normal mode) so logging doesn't block. Can add later.

## 8. SPI1 — shared bus (CAN controller, FRAM, flash)

- [ ] Mode: Full-Duplex Master. **Hardware NSS: disabled** (three GPIO chip selects).
- [ ] Frame 8-bit, MSB first, **CPOL Low, CPHA 1 Edge** (mode 0).
- [ ] Baud prescaler **/8 → 8 MHz** at 64 MHz APB2 for bring-up (later /4 = 16 MHz; MCP2518FD max is 17 MHz).
- [ ] CRC calculation off. NSS pulse off.
- [ ] DMA (optional now, useful later for flash/OTA): SPI1_RX and SPI1_TX on DMA1, normal mode, byte width.
- [ ] NVIC: SPI1 global interrupt ON if DMA is used.

## 9. Other peripherals

- [ ] **RTC**: activate clock source + calendar. (Time is set from the phone; no backup supply.)
- [ ] **CRC**: leave OFF. FRAM record CRCs use the portable software CRC-32 in `app/util/crc32.c`, so the host tests and the board give the same result.
- [ ] **IWDG**: leave OFF for bring-up; enabled later.
- [ ] **HSEM, IPCC, RNG, RF**: activate (required by the wireless stack; CubeMX asks for them when STM32_WPAN is turned on).
- [ ] Leave LPUART1, I2C1, TIM1, LPTIM, COMP, TSC unused.

## 10. STM32_WPAN middleware (BLE)

- [ ] Enable STM32_WPAN → BLE. CubeMX will ask for HSEM, IPCC, RF and RTC (section 9) and adds the sequencer (`UTIL_SEQ`).
- [ ] BLE application type: **P2P Server** (or the custom template) — it gets advertising/bonding working first.
  (Removing P2P later: see the BLE leftovers in `firmware/README.md`; disabling it alone deletes `app_ble.c`.)
  ANCS and CTS are GATT **client** code that will be written by hand afterwards.
- [ ] Device name: set both **LOCAL_NAME** (advertised name) and **GAP Device Name** to `CB750`.
- [ ] Pairing parameters:

  | Parameter | Set to | Why |
  |---|---|---|
  | `CFG_BONDING_MODE` | **1** (bonding on) | The iPhone must stay paired for ANCS. |
  | `CFG_ENCRYPTION_KEY_SIZE_MAX` / `_MIN` | leave **16 / 8** | iPhones always use 16. |
  | `CFG_SC_SUPPORT` | **enabled and mandatory** | Every iPhone that runs ANCS supports it. If pairing ever fails, try "enabled but optional". |
  | `CFG_BLE_IR`, `CFG_BLE_ER` | leave the defaults | These root keys should be unique per board, but anything set here ends up in the public repo. The firmware will generate them per board at first boot instead (see `firmware/README.md`). |
  | `CFG_KEYPRESS_NOTIFICATION_SUPPORT` | **0** (off) | The board has no keypad. |

- [ ] IO capability (**No input/no output**, "Just Works") and MITM protection (**not required**) are not in this
  CubeMX screen. They are `CFG_IO_CAPABILITY` and `CFG_MITM_PROTECTION` in the generated `app_conf.h`, and they get
  set in code with the BLE glue. Without them the default asks for a yes/no confirmation the board can't give,
  so pairing will fail until that's done. That's expected for now.
- [ ] Note the flash/RAM the generated project reserves for CPU2 (`flash` origin/length in the linker script and
  `SRAM2` sections) — we'll size the app and bootloader from that.

## 11. CPU2 wireless stack (one time, STM32CubeProgrammer over SWD)

- [ ] In the CubeWB package: `Projects/STM32_Copro_Wireless_Binaries/STM32WB1x/`. Read `Release_Notes.html` there.
- [ ] Update **FUS** first if needed, then install a BLE stack. Choose the smallest variant that supports
  **GATT client + bonding/Secure Connections as peripheral** (needed for ANCS/CTS). Use the "full" stack unless the
  release notes confirm the smaller one supports GATT client.
- [ ] Use the **install address from the release notes table for that exact binary** (it differs per stack/version).
- [ ] Record the stack name, version and install address in this repo (README) — it sets the app's flash budget.

**Chosen (CubeWB V1.25.0 release notes, checked 2026-12-05):** `stm32wb1x_BLE_Stack_full_fw.bin` at
**0x08022800**. The light stack is peripheral + GATT *server* only (no GATT client, so no ANCS/CTS). FUS:
`stm32wb1x_FUS_fw.bin` at 0x08040000 if "Read FUS infos" shows an old version (steps 4-5 of the release notes).
The table addresses assume a fresh part (SFSA = 0x8C); on a part that already has a stack, follow the release
notes' adjustment rule. The linker script stops CPU1 flash at 0x08022800 (138 KB).
After installing, read the option bytes: **SFSA must be 0x45** (0x08000000 + 0x45 × 2 KB = 0x08022800).
If it differs, update `FLASH LENGTH` in `cb750_brain/STM32WB1MMCHX_FLASH.ld`.

## 12. Generate and commit

- [ ] Generate code, build once (blank app must compile).
- [ ] Commit the `.ioc`, `Core/`, `Drivers/`, `STM32_WPAN/`, `Middlewares/`, `Utilities/`, linker script, and
  `.project`/`.cproject`. Do not commit `Debug/`, `Release/`, `Debug_Bringup/` or `.settings/` user files.
- [x] `Debug_Bringup` build configuration (`firmware/bringup/README.md`), added 2026-12-07.
- [ ] Push to GitHub.
