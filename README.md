# cb750-dash

Custom gauge system for a 1982 Honda CB750K (DOHC) cafe racer.

- **Brain board** (under the tank / tail, Hammond 1455D801 tube): reads every bike input, warning logic,
  odometer/settings in FRAM, BLE to the rider's iPhone (call/text alerts, clock), CAN link to the gauge.
- **Gauge** (cockpit, 480×480 round display, later): draws what the brain sends over CAN, drives the bar-end lights.

| Path | What |
|---|---|
| `hardware/brain_revA/` | Brain board Rev A, KiCad project (schematic, PCB, BOM, gerbers). Start with `HANDOFF.md`; harness and gauge wiring in `PINOUT.md`. |
| `firmware/` | Brain firmware (STM32WB1MMC). See `firmware/README.md`. |

Status (2026-12-05): brain Rev A PCB ordered; firmware in progress; gauge board not designed yet.

KiCad: open `hardware/brain_revA/cb750_brain.kicad_pro`. Footprint library is project-relative (`custom.pretty`).
Datasheets are not in the repo, see `hardware/brain_revA/datasheets.md`.
