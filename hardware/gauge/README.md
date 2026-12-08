# Gauge board — working notes

Not designed yet. This file collects the decisions and open questions as the gauge takes shape. Brain-side context:
`../brain_revA/HANDOFF.md` (section 3 for the gauge BOM-level choices, section 10 for gauge behaviour the brain supports).

## Decided

| Area | Decision | Date |
|---|---|---|
| Housing | **≤ 3.7" (94 mm) outside diameter**, about 2.17" (55 mm) deep, same size as the current gauge | 2026-12-08 |
| Display | DLC DLC-T2.8CHR#1, 2.8" round 480×480 (reference: `display_DLC-T2.8CHR1.md`). Rectangular/square panels in a round window rejected: ~55 mm visible circle vs ~71 mm. | 2026-12-08 |
| Face LEDs | **RPM LED bar + 6 separate indicator LEDs** in the ring between the display glass and the bezel (below) | 2026-12-08 |

## Face LED ring (working plan, 2026-12-08)

Concept renders: `concepts/` (SVG, true scale 5 px = 1 mm; regenerate with `concepts/gen.py <out-dir>`). Variants 5a
(left-to-right fill), 5b (both ends fill toward 12 o'clock), 5c (shift flash).

**Geometry.** Visible ring between the display glass (r 37.1 mm) and the bezel opening (r ≈ 41 mm, assumed): one row of
LEDs at r ≈ 39 mm. The panel's chin and FPC block about ±27° around 6 o'clock, so nothing goes there.

**RPM bar**
- About **45 addressable RGB LEDs** in 2.0 mm packages (WS2812-2020 class, ~3.7 mm pitch) over the top **236°**
  (−118° … +118° from 12 o'clock). 1.5 mm parts would allow ~60; 45 is the working number.
- Rev-light behaviour in the style of SimHub dashes, all as settings: colour ramp (green → yellow → red), fill style
  (left-to-right, or both ends toward the top), shift stages (e.g. 90 % / 95 % of the shift RPM), whole-bar flash past
  the shift point, brightness.
- RPM scale (×1000) printed or engraved on the bezel next to the bar.
- Fed by SPEED_RPM (0x101, 50 Hz); smooth by interpolating between frames if needed.

**Indicator LEDs (6, separate from the RPM bar)**
- In the bottom gap between the ends of the RPM bar and the chin, 3 per side, divider on the bezel at ±126°:

  | Side | ~Angle | LED | Colour |
  |---|---|---|---|
  | Left | −134° | Left turn | Green |
  | Left | −143° | Neutral | Green |
  | Left | −152° | Oil pressure | Red |
  | Right | +134° | Right turn | Green |
  | Right | +143° | High beam | Blue |
  | Right | +152° | Oil temperature | Amber |

- **Single-colour LEDs on their own MCU GPIOs**, not on the addressable chain, so a chain fault can't hide a warning.
- Labels engraved on the bezel.
- Everything else (battery, phone, clock not synced, gauge/brain faults, maintenance) is shown **on screen**.

**Screen in this layout:** large calculated gear in the centre (RPM ÷ speed against the gear ratios; the bike has no gear
sensor), RPM readout, speed. Other pages per HANDOFF section 10.

**Hardware consequences (to carry into the schematic)**
- 5 V rail sized for the LED bar: 45 RGB LEDs at full white is ~1.5 A; firmware caps brightness and dims from the
  ambient light sensor, but plan a ~2 A 5 V supply (the brain's LMR36006 is only 0.6 A).
- LED data from the U599 by SPI or timer + DMA; level-shift to 5 V if the LEDs need it.
- Light barrier between the LED ring and the display edge (probably part of the printed bezel), plus a diffuser.
- Board must reach the LED radius: diameter ≳ 84 mm. Depends on the housing's inner diameter.

## Proposed, not yet decided

- **One board** (round, ~80–84 mm): display on the front, all parts on the rear, FPC folded back through a slot to a
  connector on the rear; ring LEDs on the front annulus. Two boards only if the front ring proves too narrow.
- **Input protection:** the gauge 12 V comes from the brain's F3 tap **before** the brain's ideal diode, so it has fuse
  + TVS (D3) only. Gauge needs its own reverse-polarity protection (LM74700 + FET as on the brain), a small local TVS,
  pi filter and bulk cap; all parts on the raw input rated for ~40 V.

## Open

1. Measure the current gauge housing: **inner diameter** and **usable depth**. Sets board diameter, bezel opening and
   ring width.
2. Confirm the display VDD (3.3 V assumed) with DLC.
3. Check the two unclear dimensions on the display drawing (FPC 55 mm reference point, 6.75 mm).
4. LED part choice (2020 vs 1515, 5 V vs 3.3 V data), stock at Mouser.
5. U599 LQFP-100: confirm 24-bit LTDC in CubeMX (else 18-bit, COLMOD 0x66).
