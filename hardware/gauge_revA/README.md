# Gauge board — working notes

Schematic in progress (KiCad project in this folder). This file collects the decisions and open questions as the gauge takes shape. Brain-side context:
`../brain_revA/HANDOFF.md` (section 3 for the gauge BOM-level choices, section 10 for gauge behaviour the brain supports).

## Part selection rules (hand hot-air assembly)

Josh solders both boards by hand with hot air, so every part must be easy to place and reflow that way:
- **Packages with visible leads first** (SOIC, TSSOP, SOT-23, LQFP). Lead pitch ≥ 0.5 mm.
- QFN/DFN/exposed-pad parts only when there is no leaded option; prefer ones with side-wettable flanks or larger pads.
  The brain's LMR36006 (VQFN-HR) is about the limit.
- **No BGA, WLCSP/CSP, or pitch below 0.5 mm.**
- Passives **0603 minimum** (0805 where space allows); 0402 only if a part needs it (the gauge has no RF).
- Avoid SC-70/SOT-363 when a SOT-23 version exists.
- About 0.5 mm between parts; **no ICs on the bottom**. In stock now at Mouser.

## Decided

| Area | Decision | Date |
|---|---|---|
| Housing | **3.5" × 0.065" aluminium tube** shell, **2D stacked aluminium bezel and lens** and back plate, **bonded** to the tube ends (no tie rods; see "Housing" below). AutoMeter 5204 rejected (slit cup). | 2026-12-10 |
| Display | DLC DLC-T2.8CHR#1, 2.8" round 480×480 (reference: `display_DLC-T2.8CHR1.md`). Rectangular/square panels in a round window rejected: ~55 mm visible circle vs ~71 mm. | 2026-12-08 |
| Face LEDs | **RPM LED bar + 6 indicator LEDs** in the ring between the display glass and the bezel (below) | 2026-12-08 |
| LED ring board | **Separate C-shaped ring PCB** in front of the main board carrying all face LEDs and the ambient light sensor. **One addressable chain, indicators first.** (below) | 2026-12-08 |
| Main board | **One round board** (~80–84 mm): display on the front, all parts on the rear, FPC folded back through a slot to a connector on the rear | 2026-12-09 |
| Bar-ends | **Running + turn, 3 wires each** (running, turn, GND). One BTS7200-2EPA per side: CH0 running, CH1 turn. | 2026-12-09 |
| Colour depth | **24-bit LTDC**: available on the U599 LQFP-100 (pin check below) | 2026-12-09 |
| Graphics flash | **W25Q128JV 16 MB quad-SPI NOR** (same part as the brain) on OCTOSPI1 port 1: PA6 IO3, PA7 IO2, PB0 IO1, PB1 IO0, PB10 CLK, PA4 NCS (moved from PC11 so all six pins sit on one side of the MCU). Holds graphics/fonts, so code stays in internal flash. | 2026-12-09 |
| Display connector | **Hirose FH12-40S-0.5SH(55)**, bottom contact; FPC through a slot, folded inward to the rear face; panel pin n = connector pin 41 − n (`display_DLC-T2.8CHR1.md`) | 2026-12-09 |
| MCU variant | **STM32U599VJT6** (internal LDO, no SMPS inductor, 75 usable I/O) | 2026-12-09 |
| Clocks | **16 MHz HSE crystal** (FDCAN/LTDC accuracy), **no LSE** (time of day comes from the brain); PC14/PC15 spare | 2026-12-09 |
| MCU pin map | Table under "MCU pin map" below | 2026-12-09 |

## Face LED ring (working plan, 2026-12-08)

Concept renders: `concepts/` (SVG, true scale 5 px = 1 mm; regenerate with `concepts/gen.py <out-dir>`). Variants 5a
(left-to-right fill), 5b (both ends fill toward 12 o'clock), 5c (shift flash).

**Geometry.** Visible ring between the display glass (r 37.1 mm) and the bezel opening (r ≈ 41 mm, assumed): one row of
LEDs at r ≈ 39 mm. The panel's chin and FPC block about ±27° around 6 o'clock, so nothing goes there.

**RPM bar**
- **45 addressable RGB LEDs** (XL-1515RGBC-2812B, 1.5 mm, ~3.4 mm pitch) over the top **216°** (−108° … +108° from
  12 o'clock). Shortened from ±118° on 2026-12-10 to free a ~15 mm slot on each side for J8 and the light sensor.
- Rev-light behaviour in the style of SimHub dashes, all as settings: colour ramp (green → yellow → red), fill style
  (left-to-right, or both ends toward the top), shift stages (e.g. 90 % / 95 % of the shift RPM), whole-bar flash past
  the shift point, brightness.
- RPM scale (×1000) printed or engraved on the bezel next to the bar.
- Fed by SPEED_RPM (0x101, 50 Hz); smooth by interpolating between frames if needed.

**Indicator LEDs (6, physically separate from the RPM bar)**
- In the bottom gap between the ends of the RPM bar and the chin, 3 per side, divider on the bezel at ±126°:

  | Side | ~Angle | LED | Colour |
  |---|---|---|---|
  | Left | −134° | Left turn | Green |
  | Left | −143° | Neutral | Green |
  | Left | −152° | Oil pressure | Red |
  | Right | +134° | Right turn | Green |
  | Right | +143° | High beam | Blue |
  | Right | +152° | Oil temperature | Amber |

- Addressable RGB LEDs, **first in the same chain as the RPM bar** (see "Ring board" below). Colours above are set in
  firmware.
- Labels engraved on the bezel.
- Every indicator is **also shown on screen**, so a chain fault or a screen fault alone never hides a warning.
- Everything else (battery, phone, clock not synced, gauge/brain faults, maintenance) is shown **on screen** only.

## Ring board (decided 2026-12-08; schematic drawn 2026-12-10 in `../ring_revA/`)

- **C-shaped PCB**, open at 6 o'clock (panel chin and FPC pass through the gap), mounted in front of the main board at
  about the display's front plane, so the LEDs sit next to the glass.
- **Width 4.4 mm** (r 37.6–42.0 mm: display glass r 37.07 + 0.5 mm, tube inside r 42.8 − 0.8 mm). LED row at r ≈ 39.3 mm.
  Ends at about ±154° (the panel chin starts at ±155° at the LED radius).
- **LEDs: Xinglight XL-1515RGBC-2812B** (LCSC/JLCPCB C48586673, WS2812B-compatible, 1.5 × 1.5 × 0.65 mm), one 100 nF
  0402 each. **Ring board assembled by JLCPCB** (all addressable LEDs there are Extended parts: one-off loading fee).
  Pinout and land pattern checked against the datasheet (2026-12-10; local copy in `../ring_revA/datasheets/`):
  1 DO, 2 GND, 3 DI, 4 VDD; footprint `custom:Xinglight_XL-1515RGBC-WS2812B` (4 × 0.6 mm pads, 1.2 × 0.9 mm
  centres). KiCad's SK6812 EC15 pattern does **not** fit (0.9 × 0.9 mm). 5 mA per colour: 51 LEDs at full white
  ≈ 0.8 A.
- **Slots:** J1 (mates with the gauge's J8) in the right slot (~+121°, between the RPM end at +108° and the right turn
  LED at +134°); VEML7700 in the left slot (~−121°).
- **One addressable chain, 51 LEDs:** the 6 indicators first (nearest the MCU), then the 45 RPM LEDs. A failed RPM LED
  can't affect the indicators; only a fault in the data line or one of the first six LEDs can, and the screen mirrors
  every indicator for that case.
  - Chain order (2026-12-10): J1 → right turn, high beam, oil temperature → left turn, neutral, oil pressure → RPM
    bar from −108° to +108° → DOUT back to J1. The last RPM LED sits next to J1, so the DOUT return is short; the long
    run is the one data hop from the right indicators to the left ones (over the top).
  - Update time ~51 × 24 bit × 1.25 µs + reset ≈ 2 ms: far faster than the 50 Hz RPM data.
  - The last LED's DOUT returns to the main board (J8 pin 4) to detect a broken chain ("LED fault" on screen).
- **Ambient light sensor (VEML7700) on the ring board**, facing forward through a window in the bezel. Drives backlight
  and LED dimming. VEML7700-TT lies on its back: 6.8 × 3.0 mm footprint (3.4 mm radially with the solder toe, fits
  the 4.4 mm ring), long side along the ring. It stands **2.35 mm** tall against the LEDs' 0.65 mm, so the light barrier
  and diffuser layers need a pocket there. Sensitive area centred, 1.95 mm from the lead edge (window position).
  Footprint pad offset worked out from the lead drawing (Vishay gives none); checked 2026-12-10.
- **Interconnect (changed 2026-12-09):** one **board-to-board connector**, Samtec 2.0 mm single row, 7 pins: TMM header
  on the ring board's back, SMM through-hole socket on the main board's front face in the band outside the display
  (soldered from the rear). Pins: 1 +5V_LED, 2 GND, 3 LED data, 4 DOUT return, 5 3V3, 6 SDA, 7 SCL. One GND pin is
  enough (no cable; the contacts carry the 1 A LED current). 3.3 V comes from the main board (no LDO on the ring
  board). Socket height and pin length TBD from the board gap. Soldered wires, JST PH and FFC were considered; FFC/ZIF
  doesn't fit the narrow C-shaped ring.
- **PCB draft (2026-12-10, `../ring_revA/cb750_ring.kicad_pcb`), placed and routed:** generated by
  `tools/gen_ring_pcb.py`; every track and via is locked. DRC: 0 violations, 0 unconnected, matches the schematic.
  Re-run it with `--force` only while nobody has edited the board in KiCad.
  - Outline: C-shape r 37.6–42.0 mm, ends radial at ±154°, centre (100, 100) mm. Board view = front of the gauge.
  - **Black solder mask** (light leaks into the display, see "Stack").
  - 4 layers, 1.6 mm for now (thinner shortens the stack; decide with the board gap): F.Cu parts and short links,
    In1 GND plane, In2 +5V plane, B.Cu the long runs. All parts on the front except J1 (one-sided JLCPCB assembly;
    J1 is through-hole). Vias 0.6/0.3 mm (JLCPCB standard), signal tracks 0.2 mm (0.15 on B.Cu), power stubs 0.3 mm.
  - LEDs on r 39.3 mm, data (DI → DO) along the chain: GND/DI outward, VDD/DO inward; the three left indicators run
    anticlockwise in the chain, so they sit turned 180° (GND inward). Each 100 nF sits just outside its LED (r 41.0).
  - Each LED cell: inner power pad → plane via at r 38.2; outer power pad → its cap; each cap pad → its own plane
    via beyond the cap (r 41.0). Data DO → next DI straight on F.Cu. The ±152° LEDs are 1.4 mm from the board end,
    so their caps sit 1.5–2° back (C3 at +150.5°, C6 at −150°).
  - 10 µF bulk (0603) along the ring in the outer band between indicator LEDs, joined to the neighbouring cells'
    plane vias: C52 +138.5°, C53 +147°, C54 −138.5°. No room for an 0603 between RPM LEDs (3.4 mm pitch); the In2
    plane carries +5V around the ring.
  - VEML7700 at −121°, leads outward: its sensitive area lands at r ≈ 39.15 mm, on the LED row (bezel window there).
    Pad vias under the body (SCL, GND, SDA); VDD_ALS runs on F.Cu under the body to R1/C55/C56 in the gap towards
    the left turn LED (−127.3°, −129.2°, −131.1°).
  - J1 on the back: straight pin row at r 39.8 mm centred on +121°, pin 1 (+5V) at the right-turn end, pin 7 (SCL)
    at the RPM end. **The gauge's J8 must match** (same position seen from the front). Its pins come through to
    the front: trim flush or check the light barrier/diffuser clears them. DAT1 and DAT52 run on F.Cu under its pins.
  - Long runs on B.Cu as concentric lanes between the two via rows, in an order that never crosses: indicator hop
    D3 → D4 (r 38.75), SDA (39.1), SCL (39.45), 3V3 (40.45); past the RPM bar's left end the inner three drop 0.7 mm
    under the sensor's pad vias, and the D6 → D7 hop joins at r 40.0.
  - Freerouting 2.6 was tried for the long runs and left 3 of 13 connections unrouted on this narrow ring (and
    wandering tracks), so all routing is scripted.
- Main board side: 3.3 V → 5 V buffer for the LED data line (e.g. 74AHCT1G125); WS2812-class inputs need ≥ 0.7 × VDD
  (the XL-1515 datasheet says 0.5 × VDD; the buffer stays for margin).
- Idle current: each addressable LED draws ~0.5–1 mA when off → ~50 mA total, fine on ignition power.
- Daylight check: one colour channel of a 2 mm RGB LED is dimmer than a dedicated single-colour LED. Bench-test the
  chosen part in sunlight behind the diffuser; if too dim, use a larger addressable package for the 6 indicators
  (e.g. 3.5 mm) if the ring width allows.

**Screen in this layout:** large calculated gear in the centre (RPM ÷ speed against the gear ratios; the bike has no gear
sensor), RPM readout, speed. Other pages per HANDOFF section 10.

**Hardware consequences (to carry into the schematic)**
- 5 V rail sized for the LEDs: 51 RGB LEDs at full white is ~1.8 A; firmware caps brightness and dims from the
  ambient light sensor, but plan a ~2 A 5 V supply (the brain's LMR36006 is only 0.6 A).
- **Firmware caps the LED chain at ~1 A at 5 V** (total of all channels), so the gauge's worst-case draw is a known
  number for the fuse budget below.

## Power budget on the J2 feed (2026-12-08)

The gauge's 12 V comes from the brain over J2 through **F3, 3 A slow-blow** (NANO2, soldered), tapped from ignition
before the brain's PTC. Plan on ≤ ~2.2 A continuous (~75 % derating).

| Load (at 12 V, ~90 % efficient 5 V supply) | Worst case | Typical |
|---|---|---|
| LED chain, capped at 1 A at 5 V | ~0.45 A | ~0.1–0.3 A |
| Display backlight (120 mA at 12 V via boost) | ~0.15 A | ~0.15 A |
| MCU, display logic, CAN, sensor | ~0.05 A | ~0.05 A |
| **Gauge electronics** | **~0.65 A** | **~0.3–0.5 A** |
| Bar-end lights: **LED** (decided 2026-12-08), 2× BTS7200 | typ. 0.1–0.3 A each running, up to ~0.5 A each turn | |

LED bar-ends fit within F3 = 3 A with margin. Still measure the chosen bar-ends' running and turn current to confirm
(HANDOFF open item 4). If more is ever needed, the NANO2 comes in 4 A / 5 A drop-in values and the 20 AWG J2 wiring
is fine at 4 A.
- LED data from the U599 by SPI or timer + DMA, through the 5 V buffer above.
- Light barrier between the LED ring and the display edge (probably part of the printed bezel), plus a diffuser.
- Ring board outer diameter ≈ 82 mm (fits the 3.5" tube, 85.6 mm inside; see "Housing").

## MCU pin check (2026-12-09)

Checked with `tools/pinsolve.py` against ST's pin database (`STM32_open_pin_data`, the data CubeMX uses). Requirement:
24-bit LTDC (28), FDCAN, I²C, debug UART TX, LED data + backlight PWM (timer or SPI), 4 ADC (buttons, VIN, IS left,
IS right), 14 GPIO (display SPI + reset, CAN STBY, BTS7200 IN/DEN/DSEL, LED DOUT return, status LED), quad-SPI flash.
SWD, HSE, LSE and BOOT0 kept free.

| Part | Usable I/O | Without flash | With flash |
|---|---|---|---|
| STM32U599VJT6 (LDO) | 75 | 22 spare | 16 spare |
| STM32U599VJT6Q (SMPS) | 72 | 19 spare | 13 spare |

- LTDC pins are fixed (25 of 28 signals have only one pin): PE0, PE4–PE15, PD0/1/3/6, PD8–PD15. Choices: R0/R1 on
  PC6/PC7 or PE2/PE3, B1 on PB8 or PB2.
- Flash only fits on OCTOSPI1 port 1 (pins in the table above); port 2 does not.
- I²C must be I2C1–I2C4.
- Checks routing only, not clocks or I/O speed. Confirm in CubeMX once the gauge `.ioc` exists.

## MCU pin map (STM32U599VJT6, decided 2026-12-09)

Drawn on `mcu.kicad_sch`; `MCU_NETS` in `tools/gen_gauge.py` is the same table. Every alternate function below was
checked against ST's pin data.

| Function | Pins |
|---|---|
| LTDC 24-bit | R0 PE2, R1 PE3, R2 PE15, R3–R7 PD8–PD12 · G0 PE5, G1 PE6, G2–G7 PE9–PE14 · B0 PE4, B1 PB2, B2 PD14, B3 PD15, B4 PD0, B5 PD1, B6 PE7, B7 PE8 · CLK PD3, HSYNC PE0, VSYNC PE1, DE PD6 |
| Quad-SPI flash (OCTOSPI1 P1) | IO0 PB1, IO1 PB0, IO2 PA7, IO3 PA6, CLK PB10, NCS PA4 |
| Display set-up (SPI2, 3-wire 9-bit) | CS PB12, SCL PB13, SDA PB15 (bidirectional); RESET PB14; DISP_EN PD4 (display pin 31) |
| CAN | FDCAN1 RX PA11, TX PA12; transceiver STBY PA10 |
| Bar-ends (2× BTS7200) | L run PA0, L turn PA1, R run PA2, R turn PA3 (TIM2 CH1–4: running lights can be PWM-dimmed); DEN L PA5, DEN R PC4, DSEL (shared) PC5; IS L PC2, IS R PC3 (ADC1) |
| ADC1 | VIN_SENSE PC0 (IN1), buttons PC1 (IN2), IS L PC2 (IN3), IS R PC3 (IN4) |
| Ring board | LED data PB5 (SPI1/SPI3 MOSI or TIM3_CH2, so SPI or timer encoding both work), DOUT return PC7, I²C1 SCL PB6 / SDA PB7 (4.7 k pull-ups on the main board) |
| Backlight | BL_PWM PC6 (TIM8_CH1 / TIM3_CH1) to the TPS61169 CTRL pin |
| Debug / system | SWD PA13/PA14, SWO PB3, NRST → Tag-Connect TC2030 (J3, as on the brain); USART1 TX PA9 → TP7; status LED PC8 (active high); BOOT0 10 k pull-down + TP6; HSE PH0/PH1 |
| Spare (no-connect) | PA8, PA15, PB4, PB8, PB9, PC9–PC15, PD2, PD5, PD7, PD13 |

Supply pins (ST DS13086 / AN5373): 100 nF at each VDD + 10 µF bulk; VBAT and VDDUSB tied to 3V3 with 100 nF (no backup
cell, USB unused); VCAP 4.7 µF low-ESR; VDDA through a ferrite from 3V3 with 1 µF + 100 nF, VREF+ = VDDA with 100 nF.
HSE crystal: CL 8 pF, gm_crit ≈ 0.3 mA/V against the 1.5 mA/V limit.

## Schematic (KiCad project in this folder, draft)

Sheets (all drawn and laid out 2026-12-09): power, MCU + flash, display + backlight, CAN, IO. ERC: 0 errors, no
isolated labels; the netlist matches the generator's intended nets.

**Power sheet** (`power.kicad_sch`):
- J2 pigtail (same pads/order as the brain's J2) → **D1 SMBJ24CA** bidirectional TVS → **U1 LM74700 + Q1 BUK9Y22-60EL**
  ideal diode → `VIN_RP`. This follows TI's LM74700 12 V example: with a bidirectional TVS the FET must be **60 V** (a
  negative surge clamps at ~−39 V, so the FET sees ≤ 55 V). Reverse battery doesn't conduct anything, so the brain's
  soldered F3 doesn't blow. (Was "all parts ~40 V"; the 60 V FET is the one change.)
- `VIN_RP` feeds the bar-end BTS7200s (IO sheet) and, through the pi filter (L1 4.7 µH, C5 100 µF + 2× 10 µF), the buck.
- **5 V: U2 LMR16030PDDAR** (60 V, 3 A, SO-8 PowerPAD, internal compensation, non-synchronous with D2 B360A Schottky).
  Values from TI's 5 V / 3 A / 500 kHz design example; L2 XAL6060-103 (Isat 7.6 A > 5.7 A max current limit).
- **3.3 V: U3 AP7361C-33E** LDO from 5 V (SOT-223).
- `+5V_LED` to the ring board through F1 (1.5 A hold PTC), so a ring-board short doesn't drop the main 5 V.
- `VIN_SENSE` = VIN_RP × 22/122, as on the brain. `PG_5V` = buck power-good (pulled up to 5 V; TP5).

**Display sheet** (`display.kicad_sch`):
- J4 Hirose FH12-40S-0.5SH(55) wired with the reversed pin order (panel pin n = J4 pin 41 − n); MP pads to GND.
- Panel VDD 3.3 V with 4.7 µF + 100 nF at J4. PCLK through R12 22 Ω, placed at the MCU pin.
- Reset defaults: RESET 10 k pull-down, DISP 100 k pull-down, CS 10 k pull-up (panel off and in reset until firmware
  starts it; ST7701S: RESX low ≥ 10 µs, 5 ms before commands, 120 ms before Sleep Out).
- Backlight: U6 TPS61169 (SC70-5, the only package) boost from 5 V: L3 10 µH (LPS4018), D4 PMEG6010CEH 60 V,
  C39 2.2 µF 50 V, R_SET R17 1.69 Ω → 121 mA. BL_PWM (5–100 kHz) dims by scaling the current; R16 keeps it off
  during MCU reset. Open-LED OVP 36–39 V, so D4/C39 are rated above 40 V.

**CAN sheet** (`can.kicad_sch`): same circuit as the brain. U7 MCP2542FDT-E/SN (VDD 5 V, VIO 3.3 V) driven directly by
FDCAN1; R18 10 k holds STBY low (awake) during MCU reset, PA10 high = standby. The gauge is the second bus end:
split termination R19/R20 60.4 Ω + C42 4.7 nF, NUP2105L ESD (D5), test points on CANH/CANL.

**IO sheet** (`io.kicad_sch`):
- Bar-ends: U8 (left) / U9 (right) BTS7200-2EPA, CH0 running, CH1 turn, VS = VIN_RP. Per Infineon's table 24 (datasheet
  Rev 1.11): 4.7 k on IN/DEN/DSEL, 47 Ω in GND, 10 nF per output, 100 nF on VS, IS through 4.7 k / R_SENSE / 4.7 k +
  1 nF to the ADC. **R_SENSE 330 Ω** instead of 1.2 k so a fault (I_IS(FAULT) up to 10 mA) stays ≤ 3.3 V at the ADC;
  k_ILIS ≈ 665, so 0.5 A reads 0.25 V. Open-load-in-OFF diagnosis parts (R_PD, R_OL, T1) left out.
  Wires: J5/J6, 3 × 20 AWG soldered (1 running, 2 turn, 3 GND), footprint `SolderWire_1x03_P4.0mm_D1.2mm`
  (no strain-relief slots for now).
- Button pod: J7, 3 wires (A, B, common = GND). Ladder on BTN_ADC: 10 k pull-up, A 22 k, B 10 k, 100 nF →
  none 3.30 V, A 2.27 V, B 1.65 V, A+B 1.34 V (narrowest gap 0.31 V). PESD5V0S2BT ESD on the pod wires.
- Ring board link: J8, Samtec SMM 2.0 mm 1x7 socket (footprint `PinSocket_1x07_P2.00mm_Vertical`; exact SMM/TMM
  numbers TBD): 1 +5V_LED, 2 GND, 3 LED data 5 V, 4 DOUT return, 5 3V3, 6 SDA, 7 SCL.
  U10 74AHCT1G125 lifts LED data to 5 V (33 Ω series); the DOUT return is divided 10 k / 18 k to 3.2 V for PC7.

**Before ordering:** check every MPN in `cb750_gauge_bom.csv` is in stock at Mouser (not checked yet: the
session had no Mouser access), and the XAL6060-472 ratings.

**Generator:** the draft sheets come from `tools/gen_gauge.py` (each pin gets a stub and a net label; ERC + `checknet.py`
compare the netlist with the intended one). Once a sheet has been edited in KiCad, the KiCad file wins: **never
regenerate an edited sheet.** The generator enforces this: it never overwrites an existing file (only `--force`
does, for fresh drafts), and new sheets reuse any symbol already embedded in an existing sheet, so symbol edits
made in KiCad carry over. The power sheet layout and the LMR16030 / AP7361C symbols were edited by hand
(2026-12-09); new sheet boxes go on the root sheet by hand.

**Checks after every edit** (KiCad closed): `F:\KiCad\bin\kicad-cli.exe sch erc` (expect 0 errors), then export the
netlist (`sch export netlist --format kicadsexpr`) and run `tools/checknet.py <netlist> <intended json>` (the
generator writes the JSON to `%TEMP%`). `tools/snapgrid.py <sheet>` moves parts placed off the 1.27 mm grid back onto
it (re-run both checks afterwards).

## Housing (decided 2026-12-10)

**Outside** (everything you can see: bezel, lens, tube, back plate, bracket) is flat 2D parts (laser, waterjet or 2D
router) plus one cut tube: **no 3D printing, no 3D CNC**. Recesses, grooves and locating steps come from stacking
layers with different cut-outs. **Inside parts may be 3D printed** (decided 2026-12-10): display/ring carrier, light
barrier. Print them in **black ASA** (or PETG), not PLA: a closed black gauge in the sun runs past PLA's ~55–60 °C
softening point. Walls ≥ 1 mm where they must block light.

**Shell: 3.5" × 0.065" aluminium tube** (intercooler / turbo piping, usually 6061): 88.9 mm outside, 1.65 mm wall,
85.6 mm inside. Cut square to length, both ends faced flat (lathe, or sanded on a flat surface), deburred, black
anodized. Length ≈ 35–45 mm (the stack behind the bezel is roughly 25–35 mm). Check the real outside diameter and wall
with the supplier before drawing the plates.
- Rejected: **3" tube** (72.9 mm inside: smaller than the 74.1 mm display glass, no room for the LED ring);
  **NPS 3 Sch 40 pipe** (77.9 mm inside); **NPS 3-1/2** (101.6 mm outside, too big); **AutoMeter 5204** cup (slit down
  its length, so it can't be sealed; flared front). NPS 3 Sch 10 aluminium pipe (82.8 mm inside, 3 mm wall) would also
  fit if the tube is a problem.
- Board target: main board and ring board **≈ 82 mm** (3.6 mm clearance to the tube's inside diameter).

**Front: bonded bezel and lens unit.** Stack, front to back:
| Layer | Material | Job |
|---|---|---|
| Bezel ring | 2–3 mm aluminium, 88.9 mm (flush with the tube), black anodized, laser-engraved labels | Visible front; retains the lens; VEML7700 window |
| Gasket | 1 mm EPDM / silicone, or laser-cut 3M VHB | Seals lens to bezel |
| Lens | 2–3 mm hard-coated polycarbonate (or cast acrylic), laser-cut disc | Window over display and LED ring |
| Gasket | as above | Seals the lens behind |
| Bezel rear layer | aluminium, 88.9 mm | Stiffens the front unit; bonding face onto the tube rim |
| Locating step | aluminium disc just under 85.6 mm | Drops into the tube and centres the front |
| Light barrier + diffuser | Black acrylic / Delrin / FR4 ring with one cut-out per LED; thin opal acrylic ring | Stops LED light bleeding into the display and between LEDs; diffuses the LEDs |
- **Bonded** into one sealed unit with a **flexible** adhesive (laser-cut 3M VHB, or MS polymer). Not epoxy
  (polycarbonate and aluminium expand differently; a rigid joint cracks or stresses the lens in the sun). Not
  cyanoacrylate near the lens (its fumes fog and craze polycarbonate/acrylic).
- **Edge radius:** a slight round-over on the bezel's front edge with a wood router (carbide bit) after laser cutting.
  Order: laser cut → round-over → deburr → anodize → laser-engrave labels (engraving goes through the anodize). Light
  passes, a sharp carbide bit, a little lubricant (WD-40), and the ring screwed to a fixture through its holes rather
  than held by hand.

**Back plate:** ~3 mm aluminium, black anodized, two stacked layers: an outer disc at 88.9 mm (flush with the tube)
and an inner locating disc just under 85.6 mm that drops into the tube. Carries:
- **Cable gland** for the ~13 incoming wires (J2 from the brain 4, bar-ends 2 × 3, button pod 3): IP68, M16 or M20,
  nylon or nickel-plated brass, with a **multi-hole seal insert** (one hole per cable). A flange-mount sealed connector
  (e.g. Deutsch DTM receptacle) is the alternative if the gauge should unplug; ties into the open harness-connector
  decision.
- **Pressure-equalising membrane vent** (screw-in, M8 or M12). A sealed case breathes with every heat cycle; without a
  vent it pumps damp air past the seals and fogs the lens.
- **Mounting bracket:** laser-cut aluminium, bolted to the back plate (on two studs with sealing washers). Shape TBD for the mounting point (headlight ears, top yoke or handlebar clamp).

**Closing it: glued, no tie rods** (decided 2026-12-10). Tie rods were dropped: inside the tube the only space outside
the display is the ring board's 4.4 mm band (r 37.6–42.0 mm), so rods would have to break the LED row.
- **Front unit and back plate are bonded to the tube ends** with a flexible adhesive (laser-cut 3M VHB ring, or MS
  polymer / neutral-cure silicone), which also seals. Not epoxy (thermal expansion), not cyanoacrylate near the lens.
- **Electronics hang from the back plate:** standoffs from the back plate to the main board, placed behind the display
  area (the main board's rear side has room). The ring board rides on J8 and is held forward by the light-barrier
  layer of the front unit. Stack heights (display spacer, J8 Samtec heights) TBD.
- **Not serviceable once closed** (opening means cutting the bond). So the gauge **must take firmware updates over
  CAN from the brain** (gauge bootloader); SWD (TC2030) is for bring-up before closing.

**Stack (proposed 2026-12-10, v2 after review; not decided):** drawing `concepts/stack_revA.svg` (from
`concepts/gen_stack.py`; change the numbers at its top and re-run). z = 0 at the main board's front face:
| z (mm) | What |
|---|---|
| 0 → 4.12 → 6.48 | **printed carrier** (one part, black ASA): display pocket floor at 5.62, ring-board ledge at 6.48 (r 37.6–42.0), clearances for J8 and the FPC, locating pins/clips for both boards. The ring board is supported, not hung on J8 |
| 5.62 → 9.58 | display (3.96): front **0.5 mm behind the lens** (decided 2026-12-10). Air gap, never touching (Newton rings, pressure marks on the LCD, PC/glass expansion); set by the carrier floor and the barrier height, so roughly 0.2–0.8 with print and display tolerances. Optical bonding (acrylic or glass lens, soft OCA) is the fallback if the display washes out in sunlight |
| 0 → 6.48 | J8/J1 Samtec SMM socket + TMM header, mated 6.48 (samtec.com/products/smm) |
| 6.48 → 8.08 | ring board (1.6) |
| 8.08 → 10.08 | **light barrier** 2.0, printed black ASA, one cell per LED: ring board to lens 2.0 (LED tops to lens 1.35). Inner wall r 37.6–38.65 (≥ 1 mm, vertical on the display side); cells r 38.65–40.5 at the board, tapering outward only |
| 10.08 → 12.58 | **lens** 2.5, OD just under the tube ID (it and the barrier centre the front unit); **black mask on its back** with a clear display window (to r 35.07, the active area) and a **frosted window per LED** (no separate diffuser); indicator symbols are the windows themselves |
| 12.58 | tube front rim, flush with the lens front |
| 12.58 → 16.08 | gasket / VHB 1 + bezel ring 2.5, both r ≥ 41.0 so nothing opaque covers the LEDs (LED edge r 40.05) |
| 0 → −1.6 → −13.6 | main board, then 12 mm to the back plate (rear parts ≤ 2.5, gland nut, wire bends, FPC fold) |
| −13.6 → −16.6 | back plate (inner disc inside the tube, outer disc flush) |
- Gives a **tube ≈ 28 mm long** and **≈ 33 mm overall** (bezel front to back plate), plus the gland outside.
- Changed from v1 (2026-12-10 review): bezel rear layer and the inner gaskets dropped (they covered the LEDs);
  separate diffuser dropped (frosted lens edge instead); aluminium locating step dropped (lens/barrier OD locate);
  spacer extended to carry the ring board; then (inside parts may be printed) the two spacer layers became one
  printed carrier; display raised to 0.5 mm behind the lens (LEDs stay 2.0 below it).
- The whole column (lens → barrier → ring board → spacers → main board → standoffs → back plate) is solid, so the
  tube length must match it: the 1 mm gasket's compression takes the tolerance (or shim the standoffs).
- The bezel ring is now only ~3.4 mm wide (r 41.0–44.45): the indicator labels move to the lens (laser-engraved
  or frosted on its back, with the LED ring).
- **Light leaks from the LEDs into the display (2026-12-10):**
  1. *Through the barrier:* inner wall ≥ 1 mm (r 37.6–38.65) of black ASA; thin black plastic glows red when lit
     from behind. It also shields the display's side edge (display front 9.58 is above the ring board front 8.08).
  2. *Through the joints:* black foam / VHB ring on top of the barrier's inner wall under the lens, and the barrier
     seated flat on the ring board.
  3. *Inside the lens (the big one):* a frosted area scatters light in all directions and a 2.5 mm clear lens pipes
     it sideways over the display. The **black mask** on the lens back absorbs it: black from the display's active
     edge (r 35.07, also hides the 2 mm dead border and the barrier top) to the LED windows, and black between the
     LED windows (stops neighbouring RPM LEDs bleeding into each other). Indicator symbols are cut into the mask
     over their LEDs, so they light up (car tell-tale style); this replaces bezel labels (bezel ring is only
     ~3.4 mm wide now). Made in 2D: vinyl over the display window, paint the lens back matte black, laser off the
     paint for the LED windows and symbols (the laser frosts the plastic in the same pass).
  4. *Through the ring board:* **black solder mask** on the ring board (FR4 is translucent; the inner planes block
     most of it; black also stops the board reflecting light up into the cells).
- **Alternative being explored (2026-12-11, not decided):** no ring board; LEDs on the main board, and one clear-resin
  C-ring that carries the display and guides the light. Two variants, both from `concepts/gen_stack_clearring.py`:
  - v1 `stack_clearring_section.svg` / `_front.svg`: lip over the display's dead border; bezel 6.45 mm, tube ≈ 23.6,
    but the display sits 1.0 mm behind the lens.
  - **v2 (proposed after v1)** `stack_clearring_v2_section.svg` / `_front.svg`: no lip; a **comb** (base flange + one
    straight finger per LED, r 37.4–42.5, no outer web; 0.6 mm slots open at the outer edge and 0.5 mm into the flange
    so neighbouring LEDs don't bleed), clear exit r 37.4–39.4, windows r 37.5–39.3; bezel 5.0 mm (r 39.45–44.45), display 0.5 mm behind the lens, tube ≈ 23.1. The front view also shows the open question of whether the display chin fits
  the tube (it doesn't if the chin is a plain 33 mm rectangle).
- Samtec's per-part drawings couldn't be downloaded automatically; the 6.48 mm mated height is from Samtec's SMM
  page (TMM-1xx-xx-x-S-SM with SMM-1xx-02). Confirm on the SMM/TMM prints. The 12 mm rear gap is a guess until
  the gland is picked.

## Open

1. Buy the 3.5" × 0.065" tube and confirm its outside diameter and wall; then draw the plates and gaskets.
   Pick the gland, vent and mounting point (bracket shape).
2. Confirm the display VDD (3.3 V assumed) with DLC.
3. ~~Check the two unclear dimensions on the display drawing~~ Done 2026-12-09 (`display_DLC-T2.8CHR1.md`).
4. ~~LED part choice~~ Done 2026-12-10: XL-1515RGBC-2812B, JLCPCB-assembled ring board; pins and pads checked
   against the datasheet. Still to do: daylight brightness check on the bench.
5. Ring board mounting and the gap to the main board; it sets the Samtec SMM socket height and TMM pin length for J8.
6. Check Mouser stock for STM32U599VJT6, the NX3225GA-16.000M crystal and BLM18AG601SN1D (MCU sheet), and
   TPS61169DCKR, LPS4018-103MRB, PMEG6010CEH, FH12-40S-0.5SH(55) (display sheet).
   Also BTS7200-2EPAXUMA1, 74AHCT1G125GV, PESD5V0S2BT, Samtec SMM-107 / TMM-107 (IO sheet).
7. Firmware update layout with the external flash (internal dual-bank A/B for code; graphics in the W25Q128).
   Updates **must** arrive over CAN from the brain (gauge bootloader): the housing is glued shut.
