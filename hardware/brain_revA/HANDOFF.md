# HANDOFF — CB750K brain board Rev A

**Updated:** 2026-12-12

**Status:**
- **Hardware:** schematic and PCB done (DRC 0 errors, 0 unconnected, 0 parity issues), gerbers in `gerbers.zip`. PCB ordered from JLCPCB, parts from Mouser.
- **Firmware:** written in `../../firmware/` (see its `README.md`), not yet run on hardware. Bring-up: `../../firmware/bringup/CHECKLIST.md`.
- **Gauge:** see `../gauge_revA/README.md` (it covers all gauge decisions).

---

## 1. Working rules

- Use only parts **in stock now** at Mouser (preferred) or DigiKey; no backorders.
- Ask before changing anything already decided. Keep the FRAM; don't apply the declined value tweaks.
- Hardware: at most 4 layers, board as small as possible, **no ICs on the bottom**, about 0.5 mm between parts (hand reflow with hot air), 0402 only where the RF parts need it.
- The KiCad files are the source of truth. The brain's Python generators are archived: never regenerate.
- Close the schematic editor before editing a `.kicad_sch` file (no `~*.kicad_sch.lck`; lock files can be stale, ask if unsure). PCB edits: edit the file, then File → Revert in KiCad.
- Update PCB from Schematic: always leave "delete footprints with no symbol" **unticked**.
- Symbols are embedded in each sheet (no project symbol library): don't run "Update symbols from library". ERC's 120 `lib_symbol_issues` warnings come from this and are expected.

## 2. System

- **Bike:** 1982 Honda CB750K (DOHC) cafe racer. Carburetted now; an EFI conversion (rusEFI or Speeduino) may later join the CAN bus.
- **Brain (this board):** in a Hammond 1455D801 aluminium tube under the tank / tail. Reads every bike input, does the warning logic, keeps odometer and settings in FRAM, talks BLE to the rider's iPhone (ANCS alerts, clock), and will stage OTA firmware for both boards.
- **Gauge:** round cockpit gauge (`../gauge_revA/`). Receives CAN data and draws it; drives the bar-end lights, mirroring the brain's turn state.
- **Link:** one 4-wire cable (J2): fused 12 V, GND, CANH, CANL. 500 kbps arbitration. The brain terminates one end of the bus.

## 3. Key decisions

| Area | Choice | Why / notes |
|---|---|---|
| MCU | STM32WB1MMCH6TR module (STM32WB15 + chip antenna + crystals, pre-certified) | Cortex-M4 app core + Cortex-M0+ BLE core. 320 KB flash (shared with the BLE stack), 48 KB RAM. Only 23 GPIO, all used. No CAN peripheral. |
| CAN | MCP2518FD (SPI CAN-FD controller, 40 MHz crystal) + MCP2542FD transceiver | The WB15 has no CAN. |
| Storage | FM25V02A 32 KB SPI FRAM + W25Q128JVSIQ 16 MB SPI NOR | FRAM for odometer/settings (unlimited writes). Flash stages OTA images. No EEPROM. |
| Power | F1 1.1 A PTC → D1 SMA6F24A-M3/H → LM74700 + Q1 BUK7Y3R5-40H ideal diode → pi filter → LMR36006 5 V (2.1 MHz) → AP2112K 3.3 V | Load dump and reverse battery. D1 unidirectional (24 V standoff, 39 V clamp) protects the 40 V Q1; SlimSMA (1.0 mm) to fit the enclosure. |
| Gauge 12 V | F3 Littelfuse 0454003.MR (3 A slow-blow, soldered), tapped from VIGN_IN before F1. D3 SMCJ24CA (bidirectional) on the feed. | Keeps bar-end current off the PTC. F3 rating provisional until bar-end current is measured. |
| Inputs | RPM: TLP293 opto from coil negative. Switch/lamp/speed: series R + BAT54S clamps + RC → 74LVC14 Schmitt inverters. | Behaviour in section 9. |
| AUX_IO | J1-10 → PA2. 0–3.3 V analog, or logic up to 12 V (clamped). Output only ~0.3 mA. | Spare. |
| Immobilizer | Removed | Not wanted. |
| Enclosure | Hammond 1455D801, board in the **lowest slot**; 3D-printed end plates (ASA, PC or nylon) | The antenna end must face a plastic end plate. |
| Wiring | No board connectors: soldered pigtails (cable-tie slots) to inline **Deutsch DTM** connectors. J1 = 14 wires 22 AWG on an 8-pin (J1A: power, grounds, engine) and a 6-pin (J1B: lamps, speed sensor, AUX). J2 = 4 wires 20 AWG on a 4-pin DTM. Hookup table: `WIRING.md`. | Headers are too tall for the enclosure. |
| Supplier swaps (2026-12-04) | BAT54S → onsemi SBAT54SLT1G; F2 → Bel 0ZCK0010AF2G; U12 → Nexperia 74LVC14APW,118 | Drop-in; schematic MPNs updated. |

---

## 4. PCB

- **Size and stack-up:** 78 × 38.3 mm, 4 layers, 1.6 mm. Outer copper 1 oz, inner 0.5 oz (checked OK for the 3 A strip).
- **Slot strips:** 2 mm along both long edges, no copper or parts.
- **Ends:** J1 at the left; J2 and the U4 antenna at the right.
- **Layers:** F.Cu signals + GND pour; In1 solid GND; In2 signals, 3V3 pour and the 3 A GAUGE_12V strip; B.Cu signals + GND pour.
- **JLCPCB rules (board setup + `.kicad_dru`):** 0.09 mm track/space min; vias 0.45/0.2 mm min (board uses 0.6/0.3 and 0.8/0.4); 0.45 mm pad hole-to-hole; 0.28 mm PTH-to-copper; 0.3 mm copper-to-edge; silk 1.0/0.15 mm.
- **High-voltage spacing:** 0.8 mm outer / 0.3 mm inner around RPM_IN_P and RPM_R1 (coil spikes ~200–400 V).
- **Remaining DRC warnings:** 113 library-footprint version notices; 112 silk references at 0.8 mm (below JLCPCB's 1.0 mm; left as is).
- **Silkscreen:** designators only. C45, D9 and R43 hidden for lack of room (still on Fab).
- **Via-in-pad:** about 93 vias sit in SMD pads. **Order with "Epoxy filled & capped" via covering**, otherwise solder wicks.

### JLCPCB order options
4 layers, 78 × 38.3 mm, 1.6 mm, FR-4 TG155+, stackup JLC04161H-7628, no impedance control, ENIG, outer 1 oz, inner 0.5 oz, via covering epoxy filled & capped, min via 0.3/0.6 mm, outline tolerance ±0.2 mm, no castellations/gold fingers/edge plating. Optional frameless top-side stencil.

### Enclosure fit (checked 2026-12-03 against Hammond's 1455D801 model)
Lowest slot: 0.6 mm side clearance, 1.15 mm engagement, 80 mm tube. Under the board 2.0 mm (tallest bottom part D1, 1.0 mm). Above the board ≥ 16 mm in the middle (C4, 10.5 mm, has ~5.7 mm to spare); the screw channels sit 3.4 mm above the board along the outer 3 mm of each edge. Trim J1/J2 wire ends flush on the bottom. The middle slot does not fit.

J1-end cap: `enclosure/` (CadQuery model, STEP, STL). Four parts laid out like Hammond's end: a ring (bezel) over the tube end; a cap plate inside it in two pieces, a C-shaped body with a rubber grommet seat and a removable T-shaped top piece (two M2.6 screws), so the cap comes off without de-pinning the plug; and a separate funnel-topped spacer cable-tied to the board for the wires to lie on. The ring must be threaded onto the wires before they are soldered or pinned. Ring variants with M5 mounting feet (one or both sides). J2-end cap: ring done (same as J1's; one-foot version mirrored so both feet are on the same side, away from the antenna); plate, top piece and spacer wait on the grommet's measurements.

---

## 5. Power behaviour (matters for firmware)

- Everything runs from **switched ignition** (J1-1). No always-on supply: at key-off everything loses power, including the RTC (VBAT tied to 3V3). So the clock re-syncs from the phone at every key-on ("--:--" until then), and the odometer must already be in FRAM when power drops.
- Hold-up after key-off is a few tens of ms at most (C4 330 µF + C3/C5/C6). Nothing relies on it: no brownout save.
- Rails: VIN_RP (after the ideal diode, ≈ battery) → 5 V (LMR36006, 600 mA) → 3.3 V (AP2112K, 600 mA). 5 V feeds the CAN transceiver, the neutral/oil-switch wetting pull-ups and (through F2, 100 mA PTC) the speed sensor (SENS_5V, J1-12).
- Power LED D2 is on whenever 3.3 V is up (not firmware controlled).
- Cranking: the battery can dip to ~8–9 V; the buck holds 5 V down to ~6 V input. Firmware treats VIN < 10 V as cranking and suppresses voltage warnings.

---

## 6. Connector pinouts

**J1 (bike harness) and J2 (gauge): see `WIRING.md`.**

### J3 — SWD (Tag-Connect TC2030-IDC footprint; no part on the board)
1 +3V3 (target sense) · 2 SWDIO · 3 NRST · 4 SWCLK · 5 GND · 6 SWO not connected (not bonded out on the WB1MMC).
Needs a **TC2030-IDC cable** + ST-LINK. This is the only programming path (see BOOT0 below).

### Test points
TP1 VIN_RP · TP2 +5V · TP3 +3V3 · TP4/TP12 GND · TP5 UART_TX (PB6) · TP8 PG_5V (buck power-good, not routed to the MCU) · TP9 BOOT0 · TP10 CANH · TP11 CANL.

---

## 7. MCU pin map (U4 = STM32WB1MMC; module pad numbers)

All 23 GPIOs are used; PB1 and PB2 are left unconnected on purpose (RF-sensitive). CubeMX setup: `../../firmware/docs/cubemx_checklist.md`.

| MCU pin | Pad | Net | Dir | Function / peripheral | Electrical notes |
|---|---|---|---|---|---|
| PA0 | 37 | SPEED_N | In | **TIM2_CH1** input capture | 74LVC14 output, inverted speed pulse |
| PA1 | 11 | RPM | In | **TIM2_CH2** input capture | Opto collector, 10 k pull-up (R31) + 1 nF (C37); **low while opto LED on** |
| PA2 | 13 | AUX_IO | In/Out | ADC1_IN7 or GPIO (spare) | 10 k series (R7), BAT54S clamp, 10 nF |
| PA3 | 28 | OILT_SENSE | In | **ADC1_IN8** | 1 k pull-up to 3V3 (R44), 1 k series (R45), 100 nF, clamp |
| PA4 | 9 | CAN_CS | Out | SPI1 CS for MCP2518FD (GPIO) | 10 k pull-up (R20) |
| PA5 | 39 | SPI_SCK | Out | **SPI1_SCK** | Shared bus |
| PA6 | 12 | SPI_MISO | In | **SPI1_MISO** | Shared bus |
| PA7 | 29 | SPI_MOSI | Out | **SPI1_MOSI** | Shared bus |
| PA8 | 10 | TURN_L_N | In | GPIO / EXTI8 | Low = left lamp lit |
| PA9 | 38 | VIN_SENSE | In | **ADC1_IN4** | 100 k / 22 k divider from VIN_RP, 100 nF |
| PA10 | 36 | NEUTRAL | In | GPIO, polled | High = in neutral |
| PA11 | 32 | OIL_LOW | In | GPIO, polled | High = oil pressure LOW (normal at key-on, engine stopped) |
| PA12 | 30 | CAN_INT | In | GPIO / EXTI12, falling edge | MCP2518FD nINT, active low, 10 k pull-up (R21) |
| PA13 | 35 | SWDIO | — | SWD | Keep SWD enabled |
| PA14 | 34 | SWCLK | — | SWD | Keep SWD enabled |
| PB0 | 41 | STATUS_LED | Out | GPIO (red LED D5 via 1 k to GND) | **Active high.** 2.7 pF C24 required by ST on this RF-sensitive pin; slow toggling only |
| PB1 | 40 | — | — | Not connected | RF-sensitive; leave analog |
| PB2 | 42 | — | — | Not connected | RF-sensitive; leave analog |
| PB4 | 33 | FRAM_CS | Out | SPI1 CS for FM25V02A (GPIO) | 10 k pull-up (R13) |
| PB5 | 26 | FLASH_CS | Out | SPI1 CS for W25Q128 (GPIO) | 10 k pull-up (R14) |
| PB6 | 27 | UART_TX | Out | **USART1_TX** debug log → TP5 | TX only (USART1 in single-wire half-duplex mode); **no RX pin** |
| PB7 | 25 | TURN_R_N | In | GPIO / EXTI7 | Low = right lamp lit |
| PB8 | 14 | HIBEAM_N | In | GPIO, **polled** | Low = high beam on. Shares EXTI8 with PA8, so no interrupt. |
| BOOT0 | 22 | BOOT0 | — | 10 k pull-down (R10); TP9 to strap high | ROM bootloader not usable (no UART RX/USB). Program over SWD. |
| NRST | 23 | NRST | — | 100 nF (C23), to J3-3 | |
| ANT_OUT/ANT_IN | 7/6 | RF | — | R11 0 Ω bridges them → internal chip antenna (AN5165) | |
| VDD, VDDSMPS, VDDA, VBAT | 20/16/18 | +3V3 | — | All on 3V3 | VBAT has no backup supply |

Checked against DS13258 Rev 10 (2026-12-04). VREFINT = ADC1_IN13. The module contains the 32 MHz HSE and 32.768 kHz LSE crystals and the SMPS inductor.

---

## 8. External devices on SPI1 (shared bus, separate GPIO chip selects)

| Device | CS | Mode | Max SCK | Notes |
|---|---|---|---|---|
| MCP2518FD CAN-FD controller (U5) | PA4 | 0 or 3 | 0.85 × 40 MHz / 2 = **17 MHz** | Read OSC.OSCRDY after reset before configuring. |
| FM25V02A FRAM, 32 KB (U6) | PB4 | 0 or 3 | 40 MHz | WP and HOLD tied high. 2-byte addresses, no write delay. RDID 0x9F checked at boot. |
| W25Q128JV 16 MB NOR flash (U7) | PB5 | 0 or 3 | 133 MHz (50 MHz for 0x03 read) | WP/HOLD tied high: single-SPI only. JEDEC ID EF 40 18. |

SPI1 runs mode 0 at 8 MHz (16 MHz possible later). All SPI1 traffic runs from `app_main_poll()`, so no locking is needed.

### MCP2518FD details
- **Clock:** 40 MHz crystal Y1 (CX3225SA40000D0PTWCC), no PLL. CLKO/SOF (pin 3) unused.
- **INT0/GPIO0 (pin 9) = XSTBY:** IOCON.XSTBYEN drives the MCP2542FD STBY pin (low = normal). R22 pulls STBY low so the transceiver is awake while GPIO0 is high-Z after reset.
- **INT1/GPIO1 (pin 8):** unused, no connect.
- **nINT (pin 4) → PA12.**
- **TXCAN/RXCAN** go directly to the MCP2542FD (VDD 5 V, VIO 3.3 V).
- **Bus:** 500 kbps arbitration, 2 Mbps data phase (CAN-FD only for the firmware relay; everything else is classic CAN). Protocol: `../../firmware/docs/can_protocol.md`.
- **Termination:** split, 2 × 60.4 Ω + 4.7 nF to GND. The gauge terminates the other end.
- **Protection:** NUP2105L on CANH/CANL.

---

## 9. Inputs — what the firmware sees

All digital inputs pass through 74LVC14 Schmitt inverters (3.3 V), so polarity is inverted relative to the harness.

| Input | Harness side | MCU signal | Active state | Notes |
|---|---|---|---|---|
| Neutral | Switch to GND, 2.2 k pull-up to 5 V (~2 mA wetting) | PA10 NEUTRAL | **High = neutral** | Debounced 20 ms |
| Oil pressure | Switch grounds at low pressure, 2.2 k pull-up to 5 V | PA11 OIL_LOW | **High = low oil pressure** | High at key-on before the engine runs: shown as the normal oil lamp; a warning only when RPM > 500 (setting) for > 2 s |
| High beam | +12 V when on; 33 k / 10 k divider (2.8 V at 12 V) | PB8 HIBEAM_N | **Low = on** | |
| Turn left | +12 V when lamp lit (flashes ~1–2 Hz) | PA8 TURN_L_N | **Low = lamp lit** | Each edge goes to the gauge at once (bar-end lamps in step). "Signal active" holds ~1 s after the last pulse. |
| Turn right | same | PB7 TURN_R_N | **Low = lamp lit** | same |
| Speed | 3-wire Hall at the front wheel: red J1-12 (5 V), black GND, yellow J1-4. 4.7 k pull-up to SENS_5V. One pulse per magnet (several magnets planned, same pole to the sensor). | PA0 SPEED_N (TIM2_CH1) | Sensor pulls low at the magnet → SPEED_N goes **high** | Period by input capture (TIM2 32-bit, 1 µs). Magnets per wheel rev (1–64) and tyre circumference are settings; blanking (400 km/h), stopped (< 3 mph) and averaging (one wheel turn) follow from them (`speed_meter_cfg`). Sensor not yet bench-tested at 5 V; if it won't switch, feed it 12 V in the harness (no firmware change). |
| RPM | Coil negative (J1-3) via 2 × 4.7 k + 1 k, 15 V zener clamp → TLP293 LED; J1-11 = engine ground | PA1 RPM (TIM2_CH2), 10 k pull-up | Opto LED on (coil negative high) → RPM **low** | Wasted spark: **1 pulse/rev**. Capture the falling edge (start of the spark). Edges faster than 15 000 rpm are blanked as ringing; below 150 rpm reads 0. |
| Oil temperature | AEM 30-2012 NTC to engine ground, in a tee at the oil-pressure-switch port; R44 1 k pull-up to 3.3 V | PA3 OILT_SENSE (ADC) | — | R = 1000 × V / (3.3 − V), ratiometric (3.3 V is both pull-up and VREF+). AEM points: 60 °C 2676 Ω, 80 °C 1331 Ω, 100 °C 710 Ω, 120 °C 403 Ω, 150 °C 189 Ω. Near 3.3 V = open, near 0 V = short. |
| Battery / supply | VIN_RP via 100 k / 22 k | PA9 VIN_SENSE (ADC1_IN4) | — | V_in = V_adc × 122/22 (full scale ≈ 18.3 V). VDDA calibrated with VREFINT. VIN_RP is a few tens of mV below battery. |
| AUX_IO | J1-10 via 10 k series, clamped to 3.3 V/GND, 10 nF | PA2 | — | Analog 0–3.3 V or 12 V logic. Unused for now. |

Battery warnings (settings): low < 12.2 V with the engine off; not charging < 13.0 V with RPM > 3000; overcharging > 15.0 V.

---

## 10. Firmware design notes (brain)

Module list and status: `../../firmware/README.md`. CAN messages: `../../firmware/docs/can_protocol.md`.

- **Odometer/trip/maintenance in FRAM:** integer metres, two copies with sequence number + CRC, saved every 100 ms while the distance changes. No brownout save (decided 2026-12-05): key-off normally happens stopped; power lost while moving costs at most ~0.1 s of travel.
- **BLE (iPhone, no app):** GATT **client** for Apple **ANCS** (incoming/missed calls with caller name, texts from Messages) and **CTS** (clock). Bond once in iOS Bluetooth settings, reconnect at key-on. Decline-call via ANCS (button B long press on the gauge → CAN → brain). Alerts go to the gauge over CAN. Out of scope: navigation, Android.
- **OTA (not built yet; design in `../../firmware/docs/ota.md`):**
  - From the iPhone with ST's ST BLE Sensor app. Brain reboots into a loader (our copy of ST's `BLE_Ota`, first 28 KB of flash); the file's header says whether it's for the brain (written to internal flash) or the gauge (written to the W25Q128, relayed over CAN-FD to the gauge bootloader).
  - Only with the bike stopped, in neutral, from the bonded phone. Watchdog and a key-on switch combination get back into update mode if a new firmware is broken. SWD is the last-resort recovery.
  - Flash budget: CPU1 firmware 110 KB (0x08007000 up to the BLE stack).
- **Debug:** USART1 TX log at 115200 on TP5.

### Gauge-side behaviour the brain must support
- Buttons on the gauge (2-button pod, resistor ladder). A: short = next page, long = change layout. B: short = select/dismiss, long = reset trip/maintenance item or decline call. A+B = settings. Settings and resets are locked out above a set speed.
- Layouts: Classic, Minimal, Performance (shift light, 0–60/quarter-mile timers), Night, Garage (raw values, voltages, fault codes, firmware versions); startup sweep + lamp check.
- Bar-end lights: running lights on with ignition; turn lamps mirror the brain's turn state; on CAN loss the running lights stay on and NO DATA shows.

### Where the old design spec is out of date
The Docs design spec predates the finished hardware; where it disagrees, **this file wins**:
- Immobilizer removed (spec: DNP relay and PIN unlock).
- Soldered pigtails to inline Deutsch DTM connectors (spec: Deutsch DT on the box).
- Gauge feed fuse is a soldered NANO2 3 A, F3 (spec: ATM blade).
- Battery voltage read on the brain's VIN_RP (spec: the gauge feed).
- Oil temp sender: AEM 30-2012 in a tee at the oil-pressure-switch port (spec: dipstick sender).
- No RTC backup; re-sync each key-on (spec: battery-backed option).

---

## 11. Open items

1. Deutsch DTM harness connectors: check the size 20 contacts' wire range covers the 22 AWG J1 pigtail.
2. AUX pin use: ignition sense vs. oil pressure sensor.
3. Bench-test the Hall speed sensor at 5 V.
4. Measure the LED bar-end current and confirm F3 = 3 A (the budget in `../gauge_revA/README.md` says it holds).
5. Rev B: VBAT backup cell for the RTC?
6. Update the BOM Sheets artifact (out of date: F3, J3, D3, immobilizer removal, TP6/TP7/C25/C26 deleted, supplier swaps).
7. Order a TC2030-IDC cable + ST-LINK if not already owned.

## 12. Where things live

- `cb750_brain.kicad_pro`: root sheet (overview + MCU pin map) and `power`, `mcu`, `can`, `inputs`, `conn` sheets; `cb750_brain.kicad_pcb`, `.kicad_dru`, `gerbers.zip` (the `gerbers/` folder is local only).
- `custom.pretty` + `fp-lib-table`: vendor footprints (U2, U4, U10, J1/J2 pads, D1 SlimSMA).
- `cb750_brain_bom.csv`: ordering BOM (Mouser/DigiKey/LCSC PNs).
- `datasheets/`: local only, listed in `datasheets.md`.
- Design spec (Docs artifact, older than this file): https://claude.ai/artifact/AP4FuMCniKESq5e2JbjQA4
- BOM (Sheets artifact, outdated): https://claude.ai/artifact/KH7PWi6KQucqBnCZvwHz6y
