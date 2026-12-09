# Gauge display — DLC DLC-T2.8CHR#1 (2.8" round IPS, 480×480)

Reference values for the gauge board. Sources are in `display/` (local only, git-ignored):
- `DLC-T2.8CHR#1 Outline V1.0.pdf` — DLC mechanical drawing, Rev V1.0, 2025-05-21
- `DLC-T2.8CHR#1 Initial code.pdf` — DLC init sequence for the ST7701S
- `ST7701S_SPEC_ V1.2(1).pdf` — Sitronix driver IC spec, V1.2 (2017-10)
- `DLC-T2.8CHR#1.stp` — DLC 3D model (Pro/E export, 2025-05-21); use for the housing and the KiCad 3D view

## Summary

| Item | Value |
|---|---|
| Type | 2.8" IPS TFT, transmissive, all-direction viewing, no touch panel |
| Resolution | 480 (RGB) × 480 |
| Driver IC | Sitronix ST7701S |
| Luminance | 1000 cd/m² typical |
| Operating / storage temperature | −30 to +85 °C / −30 to +85 °C |
| Interface | 24-bit parallel RGB (R0–7, G0–7, B0–7) + PCLK, HS, VS, DE; ST7701S set up over 3-wire SPI (CS, SCL, SDA); RESET |
| Logic supply (pin 4 VDD) | Not stated on the drawing. ST7701S: VDD 2.5–3.6 V (typ 2.8 V), VDDI 1.65–3.3 V. The module brings out one VDD pin → plan on **3.3 V**; confirm with DLC. |
| Backlight | 8 LEDs, 2 parallel strings of 4. **If = 120 mA total, Vf = 12 V.** LEDA pin 2, LEDK pin 1. |
| Connector | 40-pin FPC, 0.5 mm pitch → **Hirose FH12-40S-0.5SH(55)** on the gauge (see "FPC connector" below) |
| RoHS | Yes |

## Mechanical (mm, general tolerance ±0.2)

| Dimension | Value |
|---|---|
| Glass outline diameter | **74.13 ± 0.20** |
| Active area diameter | **70.13** (2.00 border each side) |
| Overall height of the panel incl. the flat "chin" under the circle (FPC bond area) | **78.93 ± 0.20** (chin sticks out ~4.8 mm below the circle) |
| Module thickness | **3.96 ± 0.15** |
| FPC length | **55.00 ± 0.50**, from the bottom edge of the chin (panel outline) to the FPC end (checked 2026-12-09) |
| FPC tail width at contacts | 20.50 ± 0.10 |
| Contact pitch / span | 0.50 ± 0.05 / 0.5 × 39 = 19.50 ± 0.05 |
| Contact width / length | 0.30 ± 0.03 / 3.50 ± 0.30 |
| First contact to FPC edge | 0.50 ± 0.10 |
| FPC thickness at contacts (with stiffener) | 0.30 ± 0.05 |
| Stiffener length | 5.0 ± 0.5 |
| FPC tail offset | 6.75 ± 0.50 from the left edge of the chin to the left edge of the 20.5 mm tail (front view); the tail is roughly centred under the ~33 mm chin (checked 2026-12-09) |

- **Contact side:** the contacts face the **back** of the panel (drawn on the rear view; the stiffener is on the front).
- Pin 1 is on the left in the front view (pin 40 on the right).
- The FPC carries a small component near the panel (drawn as a black square on the front view, ~3 mm from the
  glass). Keep the fold clear of it.


## FPC connector — Hirose FH12-40S-0.5SH(55) (checked 2026-12-09)

Source: Hirose drawing EDC3-150229-11 (`display/FH12_40S_0.5SH_55_CL05860527755_2d.pdf`, local).

- **Bottom contact** (contact point under the FPC, drawing detail a); 0.3 mm FPC; flip-lock actuator opens 90°;
  height 2.0 mm; depth 4.6–5.6 mm.
- 40-pin dimensions: A 19.5 (contact span), B 23.1 (body), F 21.5 / G 25.1 (mounting pads, inner/outer),
  H 20.5 (FPC width). The panel's FPC matches Hirose's recommended FPC: 0.5 pitch, 20.5 wide, 0.5 edge to first
  contact, 0.3 thick, contacts 3.5 long (≥ 3.5 min). Contact width 0.30 vs 0.35 recommended: within DLC's tolerance.
- **Footprint:** KiCad library `Connector_FFC-FPC:Hirose_FH12-40S-0.5SH_1x40-1MP_P0.50mm_Horizontal` (with 3D model).
  Same pads as Hirose's pattern (40 × 0.3 × 1.3 mm at 0.5; 2 × 1.8 × 2.2 mm mounting pads at ±11.65 mm, 1.5 mm gap).
  The vendor KiCad zip (`display/LIB_FH12-40S-0.5SH_55_.zip`) has identical geometry; not used.
- **Fold:** the FPC goes rearward through a slot in the main board, then folds **inward (toward the board centre)**
  onto the rear face. Two 90° folds about the same axis put the contacts facing the PCB → bottom-contact FH12 is
  right (an outward fold would need the top-contact FH12A).
- **Pin order is reversed:** seen from the rear the panel's pin 1 is on the right, while the connector (FPC entering
  from the slot side) has contact 1 on the left. So **panel pin n = connector pin 41 − n** (panel 1 LEDK → J pin 40,
  panel 40 RESET → J pin 1). The display sheet wires the connector by this rule. Re-check if the fold direction or
  connector orientation changes.
- Mounting pads (MP) to GND.

## Pinout (40-pin FPC)

| Pin | Signal | Pin | Signal | Pin | Signal | Pin | Signal |
|---|---|---|---|---|---|---|---|
| 1 | LEDK | 11 | R6 | 21 | B0 | 31 | DISP |
| 2 | LEDA | 12 | R7 | 22 | B1 | 32 | HS |
| 3 | GND | 13 | G0 | 23 | B2 | 33 | VS |
| 4 | VDD | 14 | G1 | 24 | B3 | 34 | DE |
| 5 | R0 | 15 | G2 | 25 | B4 | 35 | NC |
| 6 | R1 | 16 | G3 | 26 | B5 | 36 | GND |
| 7 | R2 | 17 | G4 | 27 | B6 | 37 | SCL |
| 8 | R3 | 18 | G5 | 28 | B7 | 38 | CS |
| 9 | R4 | 19 | G6 | 29 | GND | 39 | SDA |
| 10 | R5 | 20 | G7 | 30 | PCLK | 40 | RESET |

## Reset and power-on (ST7701S spec 7.5.5)

- RESX low pulse **≥ 10 µs**; wait **5 ms** after release before any command; Sleep Out (11h) not within
  **120 ms** of reset release; then 120 ms after Sleep Out before the rest (DLC sequence below).
- I/O supply VDDI 1.65–3.3 V (≤ VDD); the module's single VDD pin feeds both, so the 3.3 V logic matches.
- Hold RESET low while the MCU is in reset (pull-down on the display sheet), so the panel starts in a known state.

## RGB timing limits (ST7701S spec)

- PCLK (DOTCLK) cycle ≥ 33 ns → **≤ ~30 MHz**; high/low pulse ≥ 15 ns; setup/hold ≥ 5 ns.
- HS width, HBP: 2–255 clocks; HFP ≥ 2. VS width, VBP: 2–254 lines; VFP ≥ 2.
- DE mode or HV mode, selected by RGBCTR (C3h).
- With the DLC init values (480 lines + VBP 16 + VFP 12 = 508 lines; ≥ 672 PCLK per line from RTNI), 60 Hz needs
  about 672 × 508 × 60 ≈ **20.5 MHz PCLK**: within the limit.

## Init sequence (from DLC)

Sent over 3-wire SPI after reset. `FF 77 01 00 00 xx` selects the command bank (10 = BK0, 11 = BK1, 13 = BK3,
00 = back to standard commands). Format: command, then parameters.

```
FF 77 01 00 00 13
EF 08
FF 77 01 00 00 10
C0 3B 00                 ; LNESET: (0x3B+1)*8 = 480 lines
C1 10 0C                 ; PORCTRL: VBP 16, VFP 12
C2 07 0A                 ; INVSET: column inversion; RTNI 10 -> >= 512+10*16 = 672 PCLK/line
C7 00
CC 10
B0 05 12 98 0E 0F 07 07 09 09 23 05 52 0F 67 2C 11   ; positive gamma
B1 0B 11 97 0C 12 06 06 08 08 22 03 51 11 66 2B 0F   ; negative gamma
FF 77 01 00 00 11
B0 5D
B1 35
B2 81
B3 80
B5 4E
B7 85
B8 20
C1 78
C2 78
D0 88
E0 00 00 02
E1 06 30 08 30 05 30 07 30 00 33 33
E2 11 11 33 33 F4 00 00 00 F4 00 00 00
E3 00 00 11 11
E4 44 44
E5 0D F5 30 F0 0F F7 30 F0 09 F1 30 F0 0B F3 30 F0
E6 00 00 11 11
E7 44 44
E8 0C F4 30 F0 0E F6 30 F0 08 F0 30 F0 0A F2 30 F0
E9 36 01
EB 00 01 E4 E4 44 88 40
ED FF 10 BF 76 54 2A FC FF FF CF A2 45 67 FB 01 FF
EF 08 08 08 45 3F 54
FF 77 01 00 00 00
11                       ; sleep out, then wait 120 ms
3A 66                    ; COLMOD: 18 bit/pixel (see note)
36 10                    ; MADCTL: ML = 1 (vertical scan order)
35 00                    ; tearing effect on
29                       ; display on
```

**Note on 3Ah (COLMOD):** DLC's sequence sets **0x66 = 18-bit/pixel**. The ST7701S default is 0x70 (24-bit). If the
gauge wires all 24 data lines, send **0x77** (24-bit) instead; if it uses 18-bit wiring (the fallback in HANDOFF
if the U599 LQFP-100 can't do 24-bit LTDC), keep 0x66. Which data pins carry the 6 bits per colour in 18-bit mode depends on the MDT setting:
check ST7701S spec Table 12 (page 73) before wiring.
