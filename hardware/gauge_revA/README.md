# Gauge board Rev A

Draft schematic (all sheets drawn) in this folder; LED ring board in `../ring_revA/` (schematic and routed PCB draft).
This file holds the gauge decisions and open items. Brain side: `../brain_revA/HANDOFF.md` (section 10 for the gauge
behaviour the brain supports).

## Part selection rules (hand hot-air assembly)

- **Packages with visible leads first** (SOIC, TSSOP, SOT-23, LQFP), pitch ≥ 0.5 mm.
- QFN/DFN/exposed pad only when there is no leaded option; prefer side-wettable flanks or larger pads. The brain's
  LMR36006 (VQFN-HR) is about the limit.
- **No BGA, WLCSP/CSP, or pitch below 0.5 mm.**
- Passives **0603 minimum** (0805 where space allows).
- Avoid SC-70/SOT-363 when a SOT-23 version exists.
- About 0.5 mm between parts; **no ICs on the bottom**. In stock now at Mouser.
- Exception: the ring board is assembled by JLCPCB (0402 caps, 1.5 mm LEDs).

## Decided

| Area | Decision | Date |
|---|---|---|
| Housing | **3.5" × 0.065" aluminium tube**; flat 2D aluminium bezel and back plate; front unit and back plate **bonded** to the tube ends (no tie rods). Inside parts may be 3D printed. See "Housing". | 2026-12-10 |
| Display | DLC DLC-T2.8CHR#1, 2.8" round 480×480 (`display_DLC-T2.8CHR1.md`). Square panels in a round window rejected: ~55 mm visible circle vs ~71 mm. | 2026-12-08 |
| Face LEDs | **RPM LED bar (45) + 6 indicator LEDs** in a ring around the display glass | 2026-12-08 |
| LED ring board | **Separate C-shaped ring PCB** with all face LEDs and the ambient light sensor; **one addressable chain, indicators first** | 2026-12-08 |
| Main board | **One round board** (≈ 84 mm, as in the stack drawing): display on the front, all parts on the rear, FPC folded back through a slot to a connector on the rear | 2026-12-09 |
| Bar-ends | **LED, running + turn, 3 wires each** (running, turn, GND). One BTS7200-2EPA per side: CH0 running, CH1 turn. | 2026-12-09 |
| Colour depth | **24-bit LTDC** (fits the U599 LQFP-100) | 2026-12-09 |
| Graphics flash | **W25Q128JV 16 MB quad-SPI NOR** on OCTOSPI1 port 1 (pins in the pin map). Graphics and fonts; code stays in internal flash. | 2026-12-09 |
| Display connector | **Hirose FH12-40S-0.5SH(55)**, bottom contact; FPC folded inward to the rear; panel pin n = connector pin 41 − n | 2026-12-09 |
| MCU | **STM32U599VJT6** (LQFP-100, internal LDO, 75 usable I/O) | 2026-12-09 |
| Clocks | **16 MHz HSE crystal** (FDCAN/LTDC accuracy), **no LSE** (time of day comes from the brain) | 2026-12-09 |
| Firmware updates | **Over CAN from the brain** (gauge bootloader): the housing is glued shut. SWD (TC2030) only before closing. | 2026-12-10 |

## Face LED ring

Concept renders of the face: `concepts/gauge_face_5*.svg` (5 px = 1 mm; `concepts/gen.py <out-dir>`): 5a fill
left-to-right, 5b both ends toward 12 o'clock, 5c shift flash.

The panel's chin and FPC block about ±27° around 6 o'clock, so nothing goes there.

**RPM bar**
- **45 addressable RGB LEDs** at ~3.4 mm pitch over the top **216°** (±108° from 12 o'clock), leaving a slot on each
  side for J1/J8 and the light sensor.
- Rev-light behaviour in the style of SimHub dashes, all settings: colour ramp (green → yellow → red), fill style
  (left-to-right or both ends to the top), shift stages (e.g. 90 % / 95 % of shift RPM), whole-bar flash past the shift
  point, brightness.
- RPM scale (×1000) next to the bar.
- Fed by SPEED_RPM (0x101, 50 Hz); interpolate between frames if needed.

**Indicators (6)**, 3 per side in the gap between the RPM bar ends and the chin:

| Side | Angle | LED | Colour |
|---|---|---|---|
| Left | −134° | Left turn | Green |
| Left | −143° | Neutral | Green |
| Left | −152° | Oil pressure | Red |
| Right | +134° | Right turn | Green |
| Right | +143° | High beam | Blue |
| Right | +152° | Oil temperature | Amber |

- Colours set in firmware. Symbols cut into the lens mask over each LED (see "Stack").
- Every indicator is **also shown on screen**, so a chain or screen fault alone never hides a warning.
- Everything else (battery, phone, clock not synced, faults, maintenance) is on screen only.

**Screen:** large calculated gear in the centre (RPM ÷ speed against the gear ratios; no gear sensor), RPM, speed.
Other pages per HANDOFF section 10.

## Ring board (`../ring_revA/`)

- **C-shaped PCB**, open at 6 o'clock (chin and FPC pass through), r 37.6–42.0 mm (4.4 mm wide), ends at ±154°.
  LED row at r 39.3 mm.
- **LEDs: Xinglight XL-1515RGBC-2812B** (LCSC C48586673, WS2812B-compatible, 1.5 × 1.5 × 0.65 mm), 100 nF 0402
  each. Assembled by JLCPCB (Extended parts: one-off loading fee). Pins 1 DO, 2 GND, 3 DI, 4 VDD; footprint
  `custom:Xinglight_XL-1515RGBC-WS2812B` from the datasheet (KiCad's SK6812 EC15 pattern does **not** fit).
  5 mA per colour: 51 LEDs at full white ≈ 0.8 A.
- **One chain, 51 LEDs:** J1 → right turn, high beam, oil temperature → left turn, neutral, oil pressure → RPM bar
  from −108° to +108° → DOUT back to J1 (J8 pin 4 on the main board, to detect a broken chain: "LED fault" on
  screen). A failed RPM LED can't affect the indicators. Update time ≈ 2 ms, far faster than the 50 Hz RPM data.
- **Ambient light sensor VEML7700-TT** at −121°, facing forward through a window in the lens mask; drives backlight
  and LED dimming. Lies on its back (6.8 × 3.0 mm), **2.35 mm** tall against the LEDs' 0.65 mm, so the light barrier
  needs a pocket there. Sensitive area at r ≈ 39.15 mm, on the LED row. Pad offset worked out from the lead
  drawing (Vishay gives none).
- **Interconnect:** Samtec 2.0 mm 1×7 board-to-board: TMM header on the ring board's back (J1, at +121°), SMM
  through-hole socket on the main board's front (J8). Pins: 1 +5V_LED, 2 GND, 3 LED data, 4 DOUT return, 5 3V3,
  6 SDA, 7 SCL. 3.3 V comes from the main board (no LDO on the ring). Socket height and pin length TBD from the
  stack. **J8 must match J1's position** seen from the front.
- **PCB** (`cb750_ring.kicad_pcb`, generated by `tools/gen_ring_pcb.py`, every track and via locked): DRC 0
  violations, 0 unconnected. Re-run with `--force` only while nobody has edited the board in KiCad.
  - 4 layers, 1.6 mm for now: F.Cu parts and short links, In1 GND, In2 +5V, B.Cu long runs. **Black solder mask**
    (stops light leaking through the FR4). All parts on the front except J1 (through-hole).
  - Vias 0.6/0.3 mm, signal tracks 0.2 mm (0.15 on B.Cu), power stubs 0.3 mm.
  - The three left indicators run anticlockwise in the chain, so they sit turned 180°. Each 100 nF sits just outside
    its LED (r 41.0). 10 µF bulk: C52 +138.5°, C53 +147°, C54 −138.5° (no room between RPM LEDs; In2 carries +5V).
  - J1's pins come through to the front: trim flush or check the light barrier clears them.
  - Freerouting left 3 of 13 long runs unrouted on this narrow ring, so all routing is scripted.
- **Main board side:** U10 74AHCT1G125 buffers LED data to 5 V (WS2812-class inputs need ≥ 0.7 × VDD; the XL-1515
  datasheet says 0.5 × VDD, the buffer stays for margin).
- Idle: ~0.5–1 mA per LED when off, ~50 mA total.
- **Still to check:** daylight brightness of the XL-1515 behind the frosted lens on the bench.

## Power budget on the J2 feed

12 V comes from the brain over J2 through **F3, 3 A slow-blow** (NANO2, soldered), tapped from ignition before the
brain's PTC. Plan on ≤ ~2.2 A continuous (~75 % derating).

| Load (at 12 V, ~90 % efficient 5 V) | Worst case | Typical |
|---|---|---|
| LED chain, ≤ 1 A at 5 V (full white ≈ 0.8 A; firmware dims from the light sensor) | ~0.45 A | ~0.1–0.3 A |
| Display backlight (120 mA at ~12 V via boost) | ~0.15 A | ~0.15 A |
| MCU, display logic, CAN, sensor | ~0.05 A | ~0.05 A |
| **Gauge electronics** | **~0.65 A** | **~0.3–0.5 A** |
| LED bar-ends, 2× BTS7200 | up to ~0.5 A each on turn | 0.1–0.3 A each running |

Fits F3 = 3 A with margin; measure the chosen bar-ends to confirm (HANDOFF open item 4). If ever needed, NANO2
comes in 4 A / 5 A drop-in values and the 20 AWG J2 wiring is fine at 4 A.

## MCU pin check (2026-12-09)

`tools/pinsolve.py` against ST's pin database (`STM32_open_pin_data`, as CubeMX uses). Needed: 24-bit LTDC (28),
FDCAN, I²C, debug UART TX, LED data + backlight PWM, 4 ADC, 14 GPIO, quad-SPI flash; SWD, HSE, LSE and BOOT0 kept free.
STM32U599VJT6 (LDO): 75 usable I/O, 16 spare with the flash (the SMPS variant has 13).
- LTDC pins are fixed (25 of 28 signals have one pin). Flash only fits OCTOSPI1 port 1. I²C must be I2C1–I2C4.
- Checks routing only, not clocks or I/O speed. Confirm in CubeMX once the gauge `.ioc` exists.

## MCU pin map (STM32U599VJT6)

Drawn on `mcu.kicad_sch`; `MCU_NETS` in `tools/gen_gauge.py` is the same table. All alternate functions checked
against ST's pin data.

| Function | Pins |
|---|---|
| LTDC 24-bit | R0 PE2, R1 PE3, R2 PE15, R3–R7 PD8–PD12 · G0 PE5, G1 PE6, G2–G7 PE9–PE14 · B0 PE4, B1 PB2, B2 PD14, B3 PD15, B4 PD0, B5 PD1, B6 PE7, B7 PE8 · CLK PD3, HSYNC PE0, VSYNC PE1, DE PD6 |
| Quad-SPI flash (OCTOSPI1 P1) | IO0 PB1, IO1 PB0, IO2 PA7, IO3 PA6, CLK PB10, NCS PA4 |
| Display set-up (SPI2, 3-wire 9-bit) | CS PB12, SCL PB13, SDA PB15 (bidirectional); RESET PB14; DISP_EN PD4 (display pin 31) |
| CAN | FDCAN1 RX PA11, TX PA12; transceiver STBY PA10 |
| Bar-ends (2× BTS7200) | L run PA0, L turn PA1, R run PA2, R turn PA3 (TIM2 CH1–4, running lights can be PWM-dimmed); DEN L PA5, DEN R PC4, DSEL (shared) PC5; IS L PC2, IS R PC3 |
| ADC1 | VIN_SENSE PC0 (IN1), buttons PC1 (IN2), IS L PC2 (IN3), IS R PC3 (IN4) |
| Ring board | LED data PB5 (SPI1/SPI3 MOSI or TIM3_CH2), DOUT return PC7, I²C1 SCL PB6 / SDA PB7 (4.7 k pull-ups on the main board) |
| Backlight | BL_PWM PC6 (TIM8_CH1 / TIM3_CH1) to the TPS61169 CTRL pin |
| Debug / system | SWD PA13/PA14, SWO PB3, NRST → TC2030 (J3); USART1 TX PA9 → TP7; status LED PC8 (active high); BOOT0 10 k pull-down + TP6; HSE PH0/PH1 |
| Spare | PA8, PA15, PB4, PB8, PB9, PC9–PC15, PD2, PD5, PD7, PD13 |

Supply pins (DS13086 / AN5373): 100 nF per VDD + 10 µF bulk; VBAT and VDDUSB on 3V3 with 100 nF; VCAP 4.7 µF
low-ESR; VDDA through a ferrite with 1 µF + 100 nF, VREF+ = VDDA with 100 nF. HSE crystal CL 8 pF, gm_crit ≈ 0.3 mA/V
(limit 1.5 mA/V).

## Schematic (draft)

Sheets: power, MCU + flash, display + backlight, CAN, IO. ERC 0 errors; the netlist matches the generator's
intended nets.

**Power** (`power.kicad_sch`):
- J2 pigtail (same pads/order as the brain's J2) → **D1 SMBJ24CA** bidirectional TVS → **U1 LM74700 + Q1
  BUK9Y22-60EL** ideal diode → `VIN_RP`. The FET is 60 V because a negative surge clamps at ~−39 V (TI's LM74700
  12 V example). Reverse battery conducts nothing, so the brain's F3 doesn't blow.
- `VIN_RP` feeds the BTS7200s and, through the pi filter (L1 4.7 µH, C5 100 µF + 2× 10 µF), the buck.
- **5 V: U2 LMR16030PDDAR** (60 V, 3 A, SO-8 PowerPAD, D2 B360A catch diode), from TI's 5 V / 3 A / 500 kHz example;
  L2 XAL6060-103 (Isat 7.6 A > 5.7 A current limit).
- **3.3 V: U3 AP7361C-33E** LDO from 5 V.
- `+5V_LED` to the ring board through F1 (1.5 A hold PTC), so a ring short doesn't drop the main 5 V.
- `VIN_SENSE` = VIN_RP × 22/122, as on the brain. `PG_5V` = buck power-good (TP5).

**Display** (`display.kicad_sch`):
- J4 FH12-40S-0.5SH(55), reversed pin order (panel pin n = J4 pin 41 − n); MP pads to GND.
- Panel VDD 3.3 V with 4.7 µF + 100 nF at J4. PCLK through R12 22 Ω at the MCU pin.
- RESET 10 k pull-down, DISP 100 k pull-down, CS 10 k pull-up: panel off and in reset until firmware starts it.
- Backlight: U6 TPS61169 boost from 5 V: L3 10 µH (LPS4018), D4 PMEG6010CEH 60 V, C39 2.2 µF 50 V, R17 1.69 Ω →
  121 mA. BL_PWM (5–100 kHz) scales the current; R16 keeps it off during MCU reset. OVP 36–39 V, so D4/C39 are
  rated above 40 V.

**CAN** (`can.kicad_sch`): as on the brain. U7 MCP2542FDT-E/SN (VDD 5 V, VIO 3.3 V) on FDCAN1; R18 10 k holds STBY
low (awake) during MCU reset, PA10 high = standby. Second bus end: split termination R19/R20 60.4 Ω + C42 4.7 nF,
NUP2105L (D5), test points on CANH/CANL.

**IO** (`io.kicad_sch`):
- Bar-ends: U8 (left) / U9 (right) BTS7200-2EPA, VS = VIN_RP, parts per Infineon's table 24 (Rev 1.11). **R_SENSE
  330 Ω** (not 1.2 k) so a fault current (≤ 10 mA) stays ≤ 3.3 V at the ADC; k_ILIS ≈ 665, so 0.5 A reads 0.25 V.
  Open-load-in-OFF parts left out. J5/J6: 3 × 20 AWG soldered (1 running, 2 turn, 3 GND).
- Button pod J7 (A, B, common = GND). Ladder on BTN_ADC: 10 k pull-up, A 22 k, B 10 k, 100 nF → none 3.30 V,
  A 2.27 V, B 1.65 V, A+B 1.34 V (narrowest gap 0.31 V). PESD5V0S2BT ESD.
- Ring board J8 (Samtec SMM 1×7, exact part TBD). U10 74AHCT1G125 lifts LED data to 5 V (33 Ω series); the DOUT
  return is divided 10 k / 18 k to 3.2 V for PC7.

**Generator:** the draft sheets come from `tools/gen_gauge.py`. **Never regenerate a sheet edited in KiCad**; the
generator refuses to overwrite a file without `--force` and reuses symbols already embedded in existing sheets. The
power sheet layout and the LMR16030 / AP7361C symbols were edited by hand; new sheet boxes go on the root sheet by hand.

**Checks after every edit** (KiCad closed): `F:\KiCad\bin\kicad-cli.exe sch erc` (expect 0 errors), export the
netlist (`sch export netlist --format kicadsexpr`) and run `tools/checknet.py <netlist> <intended json>` (the
generator writes the JSON to `%TEMP%`). `tools/snapgrid.py <sheet>` puts parts back on the 1.27 mm grid (re-run
both checks afterwards).

## Housing

**Outside** (bezel, lens, tube, back plate, bracket): flat 2D parts (laser, waterjet or 2D router) plus one cut tube;
no 3D printing or 3D CNC. **Inside parts may be 3D printed** (carrier, light barrier) in **black ASA** (or PETG),
not PLA (a black gauge in the sun passes PLA's ~55–60 °C). Walls ≥ 1 mm where they must block light.

**Tube: 3.5" × 0.065" aluminium** (intercooler piping, usually 6061): 88.9 mm outside, 85.6 mm inside. Cut square,
ends faced flat, deburred, black anodized. Check the real diameter and wall with the supplier before drawing parts.
Rejected: 3" tube (smaller than the 74.1 mm display glass), NPS 3 Sch 40 (77.9 mm inside), NPS 3-1/2 (too big),
AutoMeter 5204 cup (slit, can't be sealed). NPS 3 Sch 10 aluminium pipe (82.8 mm inside) would also fit.

**Front:** bezel ring (aluminium, black anodized, flush with the tube) and lens (hard-coated polycarbonate or cast
acrylic) on a flexible gasket / VHB ring; layers and sizes in "Stack".
- Bond with a **flexible** adhesive (laser-cut 3M VHB or MS polymer). No epoxy (PC and aluminium expand differently),
  no cyanoacrylate near the lens (fumes fog it).
- Bezel edge: round over with a carbide router bit after laser cutting. Order: cut → round-over → deburr → anodize →
  laser-engrave. Light passes, a little lubricant, ring screwed to a fixture.

**Back plate:** ~3 mm aluminium, black anodized, two layers: outer disc 88.9 mm, inner locating disc just under
85.6 mm. Carries:
- **Cable gland** for ~13 wires (J2 4, bar-ends 2 × 3, button pod 3): IP68, M16 or M20, multi-hole seal insert. The brain
  link (J2) unplugs at its 4-pin Deutsch DTM; a flange-mount DTM receptacle here is the alternative.
- **Pressure-equalising membrane vent** (M8 or M12); without it heat cycles pump damp air in and fog the lens.
- **Mounting bracket:** laser-cut aluminium on two studs with sealing washers. Shape TBD (headlight ears, top yoke
  or handlebar clamp).

**Closing:** front unit and back plate **bonded to the tube ends** (VHB ring, MS polymer or neutral-cure silicone),
which also seals. No tie rods: the only room outside the display is the ring board's band. Electronics hang from the
back plate on standoffs behind the display area. **Not serviceable once closed.**

## Stack (proposal, not decided)

Drawing `concepts/stack_revA.svg` (from `concepts/gen_stack.py`: change the numbers at its top and re-run).
z = 0 at the main board's front face:

| z (mm) | What |
|---|---|
| 0 → 6.48 | **printed carrier** (black ASA): display pocket floor at 5.62, ring-board ledge at 6.48, clearances for J8 and the FPC, locating features for both boards. The ring board is supported, not hung on J8 |
| 0 → 6.48 | J8/J1 Samtec SMM socket + TMM header, mated 6.48 |
| 5.62 → 9.58 | display (3.96), front **0.5 mm behind the lens** (air gap, never touching; ~0.2–0.8 with tolerances). Optical bonding is the fallback if it washes out in sunlight |
| 6.48 → 8.08 | ring board (1.6) |
| 8.08 → 10.08 | **light barrier** 2.0, printed black ASA, one cell per LED. Inner wall r 37.6–38.65 (≥ 1 mm); cells r 38.65–40.5, tapering outward |
| 10.08 → 12.58 | **lens** 2.5, OD just under the tube ID (lens and barrier centre the front unit). **Black mask on its back**: clear display window to r 35.07, a frosted window per LED, indicator symbols cut into it |
| 12.58 | tube front rim, flush with the lens front |
| 12.58 → 16.08 | gasket / VHB 1 + bezel ring 2.5, both r ≥ 41.0 so nothing opaque covers the LEDs |
| 0 → −13.6 | main board 1.6, then 12 mm to the back plate (rear parts ≤ 2.5, gland nut, wire bends, FPC fold) |
| −13.6 → −16.6 | back plate |

- Tube ≈ 28 mm long, ≈ 33 mm overall plus the gland. The column is solid, so the gasket's compression (or shims
  under the standoffs) takes the tolerance.
- Bezel ring only ~3.4 mm wide (r 41.0–44.45), so labels live in the lens mask.
- **Light leaks into the display:** barrier inner wall ≥ 1 mm thick; black foam/VHB on top of it under the lens;
  black mask on the lens back from the active edge to the LED windows and between LEDs (painted matte black, laser
  removes paint for windows and symbols, frosting the plastic in the same pass); black solder mask on the ring board.
- Samtec's 6.48 mm mated height is from the SMM product page (TMM-1xx-xx-x-S-SM with SMM-1xx-02); confirm on the
  prints. The 12 mm rear gap is a guess until the gland is picked.

**Alternative being explored (2026-12-11):** no ring board; LEDs on the main board and one clear-resin C-ring that
carries the display and guides the light (`concepts/gen_stack_clearring.py`):
- v1 (`stack_clearring_section.svg` / `_front.svg`): lip over the display's dead border; bezel 6.45 mm, tube ≈ 23.6,
  but the display sits 1.0 mm behind the lens.
- **v2** (`stack_clearring_v2_*.svg`): a **comb** (base flange + one straight finger per LED, r 37.4–42.5, no outer
  web; 0.6 mm slots so neighbouring LEDs don't bleed); bezel 5.0 mm, display 0.5 mm behind the lens, tube ≈ 23.1.
  The front view also shows the open question of whether the display chin fits the tube (not if the chin is a plain
  33 mm rectangle).

## Open

1. Pick the stack: ring board (above) or clear light-guide ring. Then fix the Samtec heights (or drop J8/J1).
2. Buy the tube and confirm its diameter and wall; then draw plates and gaskets. Pick the gland, vent and mounting
   point.
3. Confirm the display VDD (3.3 V assumed) with DLC.
4. Daylight brightness check of the XL-1515 on the bench.
5. Check Mouser stock for every MPN in `cb750_gauge_bom.csv` (not checked yet), and the L1 XAL6060-472 ratings.
6. Gauge firmware update layout: internal dual-bank A/B for code, graphics in the W25Q128; updates arrive over CAN
   from the brain.
