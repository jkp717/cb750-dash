# HANDOFF — CB750K custom gauge system (Brain board)

**Updated:** 2026-12-09

**Status:**
- **Brain board Rev A hardware:** schematic and PCB done. DRC: 0 errors, 0 unconnected, 0 schematic-parity issues. Gerbers exported (`gerbers.zip`). The PCB is being ordered from JLCPCB, and all parts from Mouser (cart `Cart_Dec04_0136PM.xls`).
- **Next:** brain firmware (this document's section 8 onward is written for that), then hardware bring-up once boards and parts arrive.
- **Firmware (started 2026-12-04):** in this repo under `firmware/` (GitHub `jkp717/cb750-dash`, branch `main`). STM32CubeIDE toolchain; the CubeMX project is generated on Josh's desktop from `firmware/docs/cubemx_checklist.md`. Hardware-independent modules live in `firmware/app/`.
- **Gauge board:** Rev A schematic in progress in `../gauge_revA/` (all sheets drawn 2026-12-09). Decisions and open items: `../gauge_revA/README.md`, which supersedes the gauge rows in section 3.

---

## 1. Working rules (from Josh)

- Keep answers concise.
- Use only parts **in stock now** at Mouser (or DigiKey); no backorders. Mouser is the preferred supplier (DigiKey shipping is too expensive).
- Ask before changing anything already decided. In particular, keep the FRAM, and don't apply the declined value tweaks.
- Hardware: at most 4 layers, board as small as possible, **no ICs on the bottom**, about 0.5 mm between parts (Josh reflows by hand with hot air), 0402 only where the RF parts need it.
- The KiCad files are the source of truth. The Python generators are gone (archived), so never regenerate.
- Before editing a `.kicad_sch` file, the schematic editor must be closed (no `~*.kicad_sch.lck`). PCB edits: edit the file, then Josh runs File → Revert. Lock files can be stale; ask if unsure.
- In Update PCB from Schematic, always leave "delete footprints with no symbol" **unticked**.
- Symbols are embedded in each sheet and there is no project symbol library, so don't run "Update symbols from library". (ERC shows 120 `lib_symbol_issues` warnings because of this; they are expected.)

## 2. System

- **Bike:** 1982 Honda CB750K (DOHC) cafe racer. Carburetted now; an EFI conversion (rusEFI or Speeduino) is planned and may later join the CAN bus.
- **Brain board (this project):** in a Hammond 1455D801 aluminium tube under the tank / tail area. It reads every bike input, does the warning logic, stores odometer and settings in FRAM, talks BLE to the rider's iPhone (ANCS alerts, clock), and stages OTA firmware for both boards.
- **Gauge board (Rev A schematic in progress, `../gauge_revA/`):** Round gauge in the cockpit, ≤ 3.7" (94 mm) outside diameter. 480×480 round display, LED ring board (RPM bar + 6 indicators, ambient light sensor), 2-button handlebar pod. It only receives CAN data and draws it. It also drives the bar-end lights (2× BTS7200-2EPA), mirroring the turn-signal state the brain sends.
- **Link:** one 4-wire cable (J2): fused 12 V, GND, CANH, CANL. CAN-FD controller, 500 kbps nominal. The brain is one terminated end of the bus.

## 3. Key decisions

| Area | Choice | Why / notes |
|---|---|---|
| MCU | STM32WB1MMCH6TR module (STM32WB15 + chip antenna + crystals, pre-certified) | In stock. Cortex-M4 app core + Cortex-M0+ BLE core. 320 KB flash (shared with the BLE stack), 48 KB RAM. Only 23 GPIO, all used. No CAN peripheral. |
| CAN | MCP2518FD (SPI CAN-FD controller, 40 MHz crystal) + MCP2542FD transceiver | The WB15 has no CAN. |
| Storage | FM25V02A 256 kbit (32 KB) SPI FRAM + W25Q128JVSIQ 16 MB SPI NOR flash | FRAM for odometer/settings (unlimited writes, no wear levelling). Flash stages OTA images. Josh rejected EEPROM. |
| Power | F1 1.1 A PTC → D1 SMA6F24A-M3/H → LM74700 + Q1 BUK7Y3R5-40H ideal diode → pi filter → LMR36006 5 V (2.1 MHz) → AP2112K 3.3 V | Handles load dump and reverse battery. D1 is unidirectional (24 V standoff, 39 V clamp) to protect the 40 V Q1. D1 was SMCJ24A (1500 W) until 2026-12-03; SlimSMA (600 W, 1.0 mm) is needed to fit the enclosure. |
| Gauge 12 V | F3 Littelfuse 0454003.MR (3 A slow-blow, soldered), tapped from VIGN_IN before F1. D3 SMCJ24CA (bidirectional) on the feed. | Bar-end current stays off the PTC. F3 rating is provisional until bar-end current is measured. |
| Inputs | RPM: TLP293 opto from coil negative. Switch/lamp/speed inputs: series R + BAT54S clamps + RC → 74LVC14 Schmitt inverters. | See section 9 for exact behaviour. |
| AUX_IO | J1-10 → PA2. 0–3.3 V analog, or logic up to 12 V (clamped). Output drive only about 0.3 mA. | Spare; replaced a second battery-sense input. |
| Immobilizer | Removed entirely | Josh won't use it. (The design spec still describes it; ignore that part.) |
| Enclosure | Hammond 1455D801, board in the **lowest slot**; 3D-printed end plates (ASA, PC or nylon) | The antenna end must face a plastic end plate. |
| Wiring | No board connectors. J1 = 14-wire 22 AWG pigtail soldered to pads (cable-tie slots) to a sealed inline connector. J2 = 4 wires 20 AWG. | Headers are too tall for the enclosure. |
| Supplier swaps (2026-12-04) | BAT54S → onsemi SBAT54SLT1G; F2 → Bel 0ZCK0010AF2G; U12 → Nexperia 74LVC14APW,118 | All drop-in; schematic MPNs updated. |
| Gauge MCU | STM32U599VJT6 (LQFP-100, internal LDO variant), built-in FDCAN, LTDC + NeoChrom GPU, TouchGFX; 16 MHz HSE, no LSE | 24-bit LTDC fits on LQFP-100; pin map in `../gauge_revA/README.md` (2026-12-09). Confirm in CubeMX once the gauge `.ioc` exists. |
| Display | DLC DLC-T2.8CHR#1 (full reference: `hardware/gauge_revA/display_DLC-T2.8CHR1.md`): 2.8" round IPS, 480×480, 1000 nits, 24-bit RGB, ST7701S driver set up over 3-wire SPI, 40-pin 0.5 mm FPC | FPC connector: Hirose FH12-40S-0.5SH(55) (or FH12A top-contact). Backlight 2×4 LEDs, 120 mA at about 12 V, TPS61169 boost from 5 V. |
| Gauge housing | **AutoMeter 5204** 3-3/8" pedestal cup with a custom bezel and lens (decided 2026-12-09; replaces the ≤ 3.7" / 55 mm target). Details in `../gauge_revA/README.md` "Housing". | Rectangular/square panels behind a round window were considered and rejected: in this housing they show at most a ~55 mm circle vs ~71 mm for the round panel. Measure the current gauge's inner diameter and usable depth before the mechanical design. |

---

## 4. PCB

- **Size and stack-up:** 78 × 38.3 mm, 4 layers, 1.6 mm. Outer copper 1 oz; inner 0.5 oz (JLCPCB default; checked OK for the 3 A strip).
- **Slot strips:** 2 mm along both long edges, no copper or parts on either side.
- **Ends:** J1 at the left end; J2 and the U4 antenna at the right end.
- **Layers:** F.Cu signals + GND pour; In1 solid GND; In2 signals, 3V3 pour and the 3 A GAUGE_12V strip; B.Cu signals + GND pour.
- **JLCPCB rules (board setup + `.kicad_dru`):** 0.09 mm track/space min; vias 0.45/0.2 mm min (board uses 0.6/0.3 and 0.8/0.4); 0.45 mm pad hole-to-hole; 0.28 mm PTH-to-copper; 0.3 mm copper-to-edge; silk 1.0/0.15 mm.
- **High-voltage spacing:** 0.8 mm outer / 0.3 mm inner around RPM_IN_P and RPM_R1 (coil spikes about 200–400 V).
- **Remaining DRC warnings:** 113 library-footprint version notices; 112 silk references at 0.8 mm (JLCPCB minimum is 1.0 mm; left as is).
- **Silkscreen:** designators only. C45, D9 and R43 hidden for lack of room (still on Fab).
- **Via-in-pad:** about 93 vias sit in SMD pads (autorouter). **Order with "Epoxy filled & capped" via covering**, otherwise solder wicks.

### JLCPCB order options
4 layers, 78 × 38.3 mm, 1.6 mm, FR-4 TG155+, stackup JLC04161H-7628, no impedance control, ENIG, outer 1 oz, inner 0.5 oz, via covering epoxy filled & capped, min via 0.3/0.6 mm, outline tolerance ±0.2 mm, no castellations/gold fingers/edge plating. Optional frameless top-side stencil.

### Enclosure fit (checked 2026-12-03 against `LIB_1455D801.zip`)
Lowest slot. Width, length and slot thickness fit (0.6 mm side clearance, 1.15 mm engagement, 80 mm tube). Under the board: 2.0 mm, tallest bottom part D1 (1.0 mm max). Above the board: at least 16 mm in the middle (C4, 10.5 mm, has about 5.7 mm to spare); the screw channels sit 3.4 mm above the board only along the outer 3 mm of each edge. Trim J1/J2 wire ends flush on the bottom. The middle slot does not fit.

---

## 5. Power behaviour (matters for firmware)

- The whole board runs from **switched ignition** (J1-1 = +12 V IGN). There is **no always-on supply**: at key-off everything loses power, including the RTC (VBAT is tied to 3V3).
  - Consequence: the clock must re-sync from the phone at every key-on (design-spec option B: show "--:--" until synced).
  - Consequence: odometer/trip must already be in FRAM when power drops. See section 10.
- Hold-up after key-off is short: roughly C4 (330 µF) + C3/C5/C6 discharging into a sub-100 mA load; the 5 V buck runs until VIN falls below about 5.5 V. Don't count on more than a few tens of milliseconds. Nothing relies on it: no brownout save (see section 10).
- Rails: VIN_RP (after the ideal diode, ≈ battery) → 5 V (LMR36006, 600 mA) → 3.3 V (AP2112K, 600 mA). 5 V feeds the CAN transceiver, the neutral/oil-switch wetting pull-ups and (through F2, 100 mA PTC) the speed sensor (SENS_5V on J1-12).
- Power LED D2 is on whenever 3.3 V is up (not firmware controlled).
- Cranking: the battery can dip to about 8–9 V. The buck keeps 5 V down to about 6 V input, so the MCU should ride through; firmware should still treat VIN < ~10 V as "cranking/low" and suppress voltage warnings.

---

## 6. Connector pinouts

**J1 (bike harness) and J2 (gauge) wiring: see `WIRING.md`.**

### J3 — SWD (Tag-Connect TC2030-IDC footprint with legs; no part on the board)
1 +3V3 (target sense) · 2 SWDIO · 3 NRST · 4 SWCLK · 5 GND · 6 SWO not connected (not bonded out on the WB1MMC).
Needs a **TC2030-IDC cable** + ST-LINK (V2/V3). This is the only programming path (see BOOT0 below).

### Test points
TP1 VIN_RP · TP2 +5V · TP3 +3V3 · TP4/TP12 GND · TP5 UART_TX (PB6) · TP8 PG_5V (buck power-good, not routed to the MCU) · TP9 BOOT0 · TP10 CANH · TP11 CANL.

---

## 7. MCU pin map (U4 = STM32WB1MMC; module pad numbers)

All 23 GPIOs are used; PB1 and PB2 are left unconnected on purpose (RF-sensitive).

| MCU pin | Pad | Net | Dir | Function / peripheral | Electrical notes |
|---|---|---|---|---|---|
| PA0 | 37 | SPEED_N | In | **TIM2_CH1** input capture (AF1) | 74LVC14 output, inverted speed pulse |
| PA1 | 11 | RPM | In | **TIM2_CH2** input capture (AF1) | Opto collector, 10 k pull-up (R31) + 1 nF (C37); **low while opto LED on** |
| PA2 | 13 | AUX_IO | In/Out | ADC or GPIO (spare) | 10 k series (R7), BAT54S clamp, 10 nF |
| PA3 | 28 | OILT_SENSE | In | **ADC** | 1 k pull-up to 3V3 at J1 side (R44), 1 k series (R45), 100 nF, clamp |
| PA4 | 9 | CAN_CS | Out | SPI1 CS for MCP2518FD (GPIO) | 10 k pull-up (R20) |
| PA5 | 39 | SPI_SCK | Out | **SPI1_SCK** (AF5) | Shared bus |
| PA6 | 12 | SPI_MISO | In | **SPI1_MISO** (AF5) | Shared bus |
| PA7 | 29 | SPI_MOSI | Out | **SPI1_MOSI** (AF5) | Shared bus |
| PA8 | 10 | TURN_L_N | In | GPIO / EXTI8 | Low = left lamp lit |
| PA9 | 38 | VIN_SENSE | In | **ADC1_IN4** | 100 k / 22 k divider from VIN_RP, 100 nF |
| PA10 | 36 | NEUTRAL | In | GPIO / EXTI | High = in neutral |
| PA11 | 32 | OIL_LOW | In | GPIO / EXTI | High = oil pressure LOW (normal at key-on, engine stopped) |
| PA12 | 30 | CAN_INT | In | GPIO / EXTI, falling edge | MCP2518FD nINT, active low, 10 k pull-up (R21) |
| PA13 | 35 | SWDIO | — | SWD | Keep SWD enabled |
| PA14 | 34 | SWCLK | — | SWD | Keep SWD enabled |
| PB0 | 41 | STATUS_LED | Out | GPIO (red LED D5 via 1 k to GND) | **Active high.** 2.7 pF C24 required by ST on this RF-sensitive pin; use slow toggling only (no fast PWM) |
| PB1 | 40 | — | — | Not connected | RF-sensitive; leave as analog/unused |
| PB2 | 42 | — | — | Not connected | RF-sensitive; leave as analog/unused |
| PB4 | 33 | FRAM_CS | Out | SPI1 CS for FM25V02A (GPIO) | 10 k pull-up (R13) |
| PB5 | 26 | FLASH_CS | Out | SPI1 CS for W25Q128 (GPIO) | 10 k pull-up (R14) |
| PB6 | 27 | UART_TX | Out | **USART1_TX** (AF7) debug log → TP5 | TX only; there is **no RX pin** |
| PB7 | 25 | TURN_R_N | In | GPIO / EXTI | Low = right lamp lit |
| PB8 | 14 | HIBEAM_N | In | GPIO, **polled** | Low = high beam on. Shares EXTI8 with PA8, so no interrupt. |
| BOOT0 | 22 | BOOT0 | — | 10 k pull-down (R10); TP9 to strap high | ROM bootloader is not usable in practice (no UART RX/USB). Program over SWD. |
| NRST | 23 | NRST | — | 100 nF (C23), to J3-3 | |
| ANT_OUT/ANT_IN | 7/6 | RF | — | R11 0 Ω bridges them → internal chip antenna (AN5165) | |
| VDD, VDDSMPS, VDDA, VBAT | 20/16/18 | +3V3 | — | All on 3V3 | VBAT has no backup supply |

**Checked against DS13258 Rev 10 (2026-12-04):** ADC channels PA2 = ADC1_IN7, PA3 = IN8, **PA9 = IN4** (not IN16 as first assumed; same pin, no hardware impact), VREFINT = IN13. Pin functions confirmed: PA0/PA1 = TIM2_CH1/CH2, PA5/6/7 = SPI1, PB6 = USART1_TX. AF numbers not verified (CubeMX assigns them). EXTI: PA8 and PB8 share line 8, so PA8 (turn L) uses EXTI and PB8 (high beam) is polled; neutral and oil-low are polled too. USART1 is set to single-wire half-duplex in CubeMX so no RX pin is claimed. Full CubeMX setup: `../../firmware/docs/cubemx_checklist.md`. The module contains the 32 MHz HSE and 32.768 kHz LSE crystals and the SMPS inductor; follow the WB1MMC datasheet/AN for SMPS and clock configuration.

---

## 8. External devices on SPI1 (shared bus, separate GPIO chip selects)

| Device | CS | Mode | Max SCK | Notes |
|---|---|---|---|---|
| MCP2518FD CAN-FD controller (U5) | PA4 | 0 or 3 | ≤ 0.85 × SYSCLK/2 = **17 MHz** with the 40 MHz crystal | Use ≤ 16 MHz (start at 4–8 MHz for bring-up). Must read OSC.OSCRDY after reset before configuring. |
| FM25V02A FRAM, 32 KB (U6) | PB4 | 0 or 3 | 40 MHz | WP and HOLD tied high. Opcodes: WREN 0x06, WRITE 0x02, READ 0x03, RDSR 0x05, RDID 0x9F (device ID check at boot). 2-byte addresses. No write delay. |
| W25Q128JV 16 MB NOR flash (U7) | PB5 | 0 or 3 | 133 MHz (50 MHz for 0x03 read) | WP/HOLD tied high, so single-SPI only (no quad). 4 KB sector erase 0x20, 64 KB block 0xD8, page program 0x02 (256 B), JEDEC ID 0x9F → EF 40 18. |

- Pick one SPI clock that suits all three (e.g. 8 MHz at bring-up, then 16 MHz), or reconfigure the prescaler per transaction. All devices are mode 0-compatible.
- Guard the bus with a mutex if an RTOS is used: CAN interrupts and FRAM/flash writes will contend.

### MCP2518FD details
- **Clock:** 40 MHz crystal Y1 (CX3225SA40000D0PTWCC), no PLL needed. CLKO/SOF (pin 3) unused.
- **INT0/GPIO0 (pin 9) = XSTBY:** set IOCON.XSTBYEN so the controller drives the MCP2542FD STBY pin automatically (low = normal, high = standby). R22 pulls STBY low so the transceiver is awake while GPIO0 is still high-Z after reset.
- **INT1/GPIO1 (pin 8):** unused, no connect (was the relay driver before the immobilizer was removed). Configure as an input or leave at default.
- **nINT (pin 4) → PA12.** Use it to service RX FIFO / TX / error interrupts.
- **TXCAN/RXCAN** go directly to the MCP2542FD (VDD 5 V, VIO 3.3 V).
- **Bus:** 500 kbps nominal (design spec). The data-phase rate is open (2 Mbps is a reasonable start if the gauge also uses FD with BRS; classic CAN 2.0 frames are also fine). The future EFI ECU (rusEFI/Speeduino) will use classic CAN at 500 kbps, so keep the arbitration rate at 500 kbps.
- **Termination:** brain end = split termination 2 × 60.4 Ω + 4.7 nF to GND. The gauge must terminate the other end.
- **Protection:** NUP2105L on CANH/CANL.
- Microchip provides a reference driver (`drv_canfdspi` in their MCP2518FD/MCP251863 application examples); porting it is the fastest route.

---

## 9. Inputs — what the firmware sees

All digital inputs pass through 74LVC14 Schmitt inverters (3.3 V), so polarity is inverted relative to the harness.

| Input | Harness side | MCU signal | Active state | Notes |
|---|---|---|---|---|
| Neutral | Switch to GND, 2.2 k pull-up to 5 V (~2 mA wetting) | PA10 NEUTRAL | **High = neutral** | Debounce ~20–50 ms |
| Oil pressure | Switch grounds at low pressure, 2.2 k pull-up to 5 V | PA11 OIL_LOW | **High = low oil pressure** | High at key-on before the engine runs; warn only when RPM > ~500 for > ~2 s, or show as the normal key-on lamp |
| High beam | +12 V when on; 33 k / 10 k divider (2.8 V at 12 V) | PB8 HIBEAM_N | **Low = on** | |
| Turn left | +12 V when lamp lit (flashes ~1–2 Hz from the bike flasher) | PA8 TURN_L_N | **Low = lamp lit** | Forward each edge to the gauge immediately (it drives the bar-end lamps in step). Also derive a "signal active" flag that holds for ~1 s after the last pulse. |
| Turn right | same | PB7 TURN_R_N | **Low = lamp lit** | same |
| Speed | 3-wire Hall at the front wheel: red J1-12 (5 V), black GND, yellow J1-4. 4.7 k pull-up to SENS_5V. One pulse per magnet; several magnets (4–8, evenly spaced, same pole to the sensor) are planned for a faster, smoother speed reading. | PA0 SPEED_N (TIM2_CH1) | Sensor pulls low at the magnet → SPEED_N goes **high** | Measure period with input capture (TIM2 is 32-bit). Speed = circumference / period. Magnets per wheel rev is a setting (1–64, SETTING_SET key 8); blanking, the stopped timeout (3 mph) and averaging (one wheel turn) follow from it (`speed_meter_cfg`). Tyre circumference is a setting. Sensor not yet bench-tested at 5 V; if it won't switch, it will be fed 12 V in the harness instead (no firmware change). |
| RPM | Coil negative (J1-3) via 2 × 4.7 k surge resistors + 1 k, 15 V zener clamp → TLP293 LED; J1-11 = engine ground | PA1 RPM (TIM2_CH2), pull-up 10 k | Opto LED on (coil negative high = igniter off, including the spark) → RPM **low** | One coil of the wasted-spark pair fires once per crank revolution → **1 pulse/rev, RPM = 60 / period(s)**. Capture the falling edge (start of the spark). Reject edges < 2 ms after the previous one (> 30 000 rpm = ringing). Expect ringing/multiple edges around the spark; a short blanking window after each accepted edge helps. Decay to 0 after ~1 s without pulses. Opto rise/fall is slow (µs), fine at these rates. |
| Oil temperature | AEM 30-2012 NTC to engine ground, in a tee at the oil-pressure-switch port; R44 1 k pull-up to 3.3 V | PA3 OILT_SENSE (ADC) | — | V = 3.3 × R / (R + 1000). R = 1000 × V / (3.3 − V) (use ratiometric math against the ADC full scale; 3.3 V is both pull-up and VREF+). AEM table: 60 °C 2676 Ω, 80 °C 1331 Ω, 100 °C 710 Ω, 120 °C 403 Ω, 150 °C 189 Ω (use the full AEM table or a Steinhart–Hart fit). Near 3.3 V = open/unplugged; near 0 V = shorted. |
| Battery / supply | VIN_RP via 100 k / 22 k | PA9 VIN_SENSE (ADC1_IN4) | — | V_in = V_adc × 122/22 = **V_adc × 5.545**. Full scale ≈ 18.3 V. 14.4 V reads 2.60 V. Average ~1 s for display. Calibrate VDDA with VREFINT. VIN_RP is a few tens of mV below battery (F1 + ideal diode). |
| AUX_IO | J1-10 via 10 k series, clamped to 3.3 V/GND, 10 nF | PA2 | — | Analog 0–3.3 V, or digital (12 V logic is safely clamped). As an output it can only source ~0.3 mA. Unused for now. |

Warning thresholds from the design spec (battery): low at startup < 12.2 V (engine off); not charging < 13.0 V with RPM > ~3000; overcharging > 15.0 V. Gate warnings on RPM so idle dips don't alarm.

---

## 10. Firmware plan (brain) — from the design spec, updated for the final hardware

### Platform suggestions
- STM32CubeIDE / CubeMX with the **STM32CubeWB** package (WB15 / WB1MMC). Start from a CubeWB BLE example for the WB15 and add the application.
- CPU2 (Cortex-M0+) needs ST's **FUS + BLE wireless stack** binary flashed once with STM32CubeProgrammer (choose the stack variant supported on WB15 and check how much of the 320 KB flash it takes; the remainder is for the app + bootloader).
- An RTOS (FreeRTOS or the CubeWB sequencer) is optional; the BLE examples use the sequencer.

### Bring-up order (hardware is untested)
The bring-up firmware and the full step-by-step checklist are in `firmware/bringup/` (`CHECKLIST.md`).
1. Power rails with a current-limited supply (TP1/TP2/TP3).
2. SWD connect, blink STATUS_LED (PB0), UART log on PB6 (TP5).
3. Each input with a signal generator / switches: neutral, oil, high beam, turns, speed (PA0), RPM (PA1), oil temp and VIN ADC.
4. SPI: FRAM RDID, flash JEDEC ID, MCP2518FD register read/write (OSC, IOCON), then CAN internal loopback, then external bus with a USB-CAN adapter.
5. BLE: advertise, bond with iPhone, ANCS, CTS.
6. Gauge link once the gauge exists (until then, test against a PC CAN tool).

### Functional blocks
- **Inputs:** capture/debounce as in section 9; compute speed (0.1 mph units), RPM, flags.
- **Odometer/trip/maintenance in FRAM (32 KB):**
  - Store odometer and trips as integer counts (e.g. wheel pulses or metres), not floats.
  - Write on every distance increment (e.g. every 0.01 mi) — FRAM has effectively unlimited endurance — so key-off loses nothing even without a brownout warning.
  - Use two copies with a sequence number + CRC, alternating, so a write interrupted by power loss can't corrupt both.
  - No brownout save (decided 2026-12-05): key-off normally happens stopped, so the periodic save (every 100 ms while the distance changes) already holds the latest value. Power lost while moving (loose connection) costs at most ~0.1 s of travel.
  - Settings record (tyre circumference, pulses/rev, units, maintenance intervals, clock format, layout choice, thresholds) with version + CRC.
- **Warnings:** oil pressure, neutral, high beam, turn L/R, battery (low/not charging/overcharge), oil temp cold/hot (user-set hot threshold; confirm a sensible limit for this air-cooled engine).
- **CAN:** send the message set below; heartbeat both ways; the gauge treats > 0.5 s silence as NO DATA.
- **BLE (iPhone, no app):**
  - Brain acts as a GATT **client** for Apple **ANCS** (incoming/missed calls with caller name, texts from Messages with sender name) and **CTS** (Current Time Service) for the clock. Advertise with the ANCS service solicitation, bond once through iOS Bluetooth settings, reconnect automatically at key-on.
  - Optional: decline-call via ANCS notification action (button B long press on the gauge → CAN → brain).
  - Forward alerts to the gauge over CAN (multi-frame for names).
  - Out of scope: navigation, Android.
- **Clock:** RTC runs while powered; sync from CTS at each connection. No backup power, so show "--:--" until synced after key-on.
- **OTA updates:**
  - Brain: phone sends the image over BLE → stored in W25Q128 → small bootloader verifies (CRC/signature) and copies to internal flash; keep the previous image as fallback.
  - Gauge: brain stores the gauge firmware + graphics in W25Q128 and relays them over CAN to the gauge bootloader with acks and checksums.
  - Only allowed with the bike stopped, in neutral, from the bonded phone. SWD remains the last-resort recovery.
  - Mind the WB15 flash budget: BLE stack + bootloader + app must fit in 320 KB; the external flash can hold large data (gauge graphics) but code runs from internal flash.
- **Debug:** USART1 TX log at 115200 on TP5; TX only.

### Draft CAN message list (IDs and exact layouts not assigned yet)
| Message | Rate | Contents |
|---|---|---|
| Speed/RPM | 50 Hz | Speed (0.1 mph), RPM |
| Status | 20 Hz + on change | Warning bits (oil, neutral, high beam, turn L/R, battery), turn-signal raw state for bar-end mirroring |
| Electrical | 2 Hz | Battery voltage |
| Odometer/trip | 1 Hz | Odometer, trip A/B |
| Engine/clock | 1 Hz | Oil temperature, cold/hot flags, time of day, clock-synced flag |
| Maintenance | At key-on / on event | Items due or nearly due, miles remaining |
| Phone alert | On event | Alert type (incoming/missed call, text) + caller/sender name over several frames |
| Gauge → brain | On event | Button presses (page, layout, select/dismiss, trip/maintenance reset, decline call), ambient light level |
| Heartbeat | 10 Hz, both ways | Alive, firmware version, fault flags |
| Firmware update | On demand | Gauge image blocks relayed by the brain, acks, checksum |
Leave ID space for a future EFI ECU on the same bus (rusEFI broadcasts its own IDs).

### Gauge-side behaviour the brain must support (for later)
- Buttons are on the gauge (2-button pod, resistor ladder on one ADC). A: short = next info page, long = change layout. B: short = select/dismiss, long = reset trip/maintenance item or decline call. A+B = settings. Riding lockout above a set speed (settings/resets need the bike stopped).
- Layouts: Classic, Minimal, Performance (shift light, 0–60/quarter-mile timers), Night, Garage (raw values, voltages, fault codes, firmware versions); startup needle sweep + lamp check.
- Bar-end lights: running lights on with ignition; turn lamps mirror the brain's turn state; on CAN loss the running lights stay on and NO DATA shows.
- Backlight from VEML7700 ambient light sensor (gauge-side only).

### Where the design spec doc is out of date
The Docs design spec was written before the hardware was finished. Where it disagrees with this file, **this file is current**. Each line is: current plan ← what the old spec says.
- Immobilizer: removed ← spec describes a DNP relay circuit and PIN unlock.
- Connectors: soldered pigtails to an inline sealed connector ← spec says Deutsch DT on the box.
- Gauge feed fuse: soldered NANO2 3 A (F3) ← spec says ATM blade fuse.
- Battery voltage: read on the brain's VIN_RP ← spec says the gauge feed.
- Oil temp sender: **AEM 30-2012 in a tee at the oil-pressure-switch port (current plan)** ← spec says a dipstick-style sender.
- RTC: no unswitched supply, so no backup; re-sync each key-on ← spec offers a battery-backed option.

---

## 11. Open items

1. Choose the inline harness connector (candidate: Molex MX150 16-way, 33472-1601 / 33482-1601). Check stock, confirm 22 AWG.
2. Update the BOM Sheets artifact (out of date: F3, J3, D3, immobilizer removal, TP6/TP7/C25/C26 deleted, supplier swaps).
3. Bench-test the Hall speed sensor at 5 V.
4. Measure bar-end light current; set the F3 rating. (2026-12-08: bar-ends will be **LED**; budget in
   `../gauge_revA/README.md` shows 3 A should hold. Confirm by measurement.)
5. Gauge board: schematic drawn (all sheets, 2026-12-09); check stock, then PCB. Gauge open items are in `../gauge_revA/README.md`.
6. Firmware: assign CAN IDs and frame layouts; decide CAN-FD data rate; check the WB15 BLE stack size vs. app/bootloader budget.
7. Order a TC2030-IDC cable + ST-LINK if not already owned.

## 12. Where things live

- **Project folder:** `hardware/brain_revA/` in the cb750-dash repo (moved from `Projects/cb750_brain_kicad_revA` on 2026-12-05):
  - `cb750_brain.kicad_pro`, root sheet (overview + MCU pin map), `power`, `mcu`, `can`, `inputs`, `conn` sheets.
  - `cb750_brain.kicad_pcb`, `cb750_brain.kicad_dru`, `gerbers/` + `gerbers.zip`.
  - `custom.pretty` + `fp-lib-table` (vendor footprints for U2, U4, U10, the J1/J2 pads, D1 SlimSMA).
  - `cb750_brain_bom.csv` (ordering BOM: Mouser/DigiKey/LCSC PNs). (`cb750_brain_schematic_bom.csv` and the Mouser cart `Cart_Dec04_0136PM.xls` are not in the folder.)
  - `datasheets/` (local only, not committed; list in `datasheets.md`). `gerbers/` is local; `gerbers.zip` is committed.
- **Design spec (Docs artifact):** https://claude.ai/artifact/AP4FuMCniKESq5e2JbjQA4 (slug `4bf69e37-ed77-439f-8c50-e8b7dcae8159`). Older than this file; see "Differences" above.
- **BOM (Sheets artifact, outdated):** https://claude.ai/artifact/KH7PWi6KQucqBnCZvwHz6y
- **Archive of removed files:** `Projects/cb750_brain_kicad_revA_removed_2026-12-03.zip` (outside the repo).
- **Backups of recent edits:** `%LOCALAPPDATA%\Temp\cb750_review\`.
