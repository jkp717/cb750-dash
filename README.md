# cb750-dash

Custom gauge system for a 1982 Honda CB750K (DOHC) cafe racer.

- **Brain board** (under the tank / tail, Hammond 1455D801 tube): reads every bike input, warning logic,
  odometer/settings in FRAM, BLE to the rider's iPhone (call/text alerts, clock), CAN link to the gauge.
- **Gauge** (cockpit, 3.5" tube): 2.8" round 480×480 display with an RPM LED bar and indicator LEDs around it;
  draws what the brain sends over CAN and drives the bar-end lights.

| Path | What |
|---|---|
| `hardware/brain_revA/` | Brain board Rev A KiCad project (schematic, PCB, BOM, gerbers). Start with `HANDOFF.md`; wiring in `WIRING.md`. |
| `hardware/gauge_revA/` | Gauge main board Rev A KiCad project (draft schematic), housing and stack concepts. Start with `README.md`. |
| `hardware/ring_revA/` | Gauge LED ring board Rev A (schematic and routed PCB draft). Decisions in the gauge `README.md`. |
| `firmware/` | Brain firmware (STM32WB1MMC). See `firmware/README.md`. |

**Status (2026-12-12):** brain Rev A PCB ordered; brain firmware written, not yet run on hardware; gauge schematic
drawn (draft), ring board routed (draft), housing stack still being decided.

Footprint libraries are project-relative (`custom.pretty` in each board folder). Datasheets are not in the repo; see
each board's `datasheets.md`.
