<h1 align="center">cb750-dash</h1>

<p align="center">
  <b>An open-source digital dash for classic analog motorcycles.</b><br>
  Round 480×480 display · LED shift light · iPhone call and text alerts · CAN bus · no phone app needed
</p>

<p align="center">
  <img alt="Status: in development" src="https://img.shields.io/badge/status-in%20development-orange">
  <img alt="MCU: STM32WB15 + STM32U599" src="https://img.shields.io/badge/MCU-STM32WB15%20%2B%20STM32U599-03234B">
  <img alt="KiCad 10" src="https://img.shields.io/badge/hardware-KiCad%2010-314CB0">
  <img alt="Bus: CAN 500 kbps" src="https://img.shields.io/badge/bus-CAN%20500%20kbps-informational">
  <a href="LICENSE"><img alt="License: MIT" src="https://img.shields.io/badge/license-MIT-green"></a>
</p>

---

cb750-dash replaces the stock cable-driven gauges on a carbureted, pre-CAN motorcycle with a modern digital
cluster. A small **brain** box hidden under the tank reads the bike's existing wiring: coil, switches, lamps, a
wheel sensor and an oil temperature sender. It sends everything over CAN to a sealed round **gauge** in the cockpit.
It doesn't need an ECU or an OBD port and it doesn't change the engine, so it suits almost any older bike with a coil
ignition and 12 V lamps.

It started on a 1982 Honda CB750K cafe racer, hence the name.

## Features

The full design; see [Project status](#project-status) for what is built so far.

**Riding**
- Speed from a Hall sensor on the front wheel. Several magnets give a fast, smooth reading; the magnet count and tyre size are settings.
- RPM from the ignition coil's negative terminal through an opto-isolated input (no tach drive needed).
- Calculated gear position (RPM ÷ speed against the gear ratios) shown large in the middle of the screen.
- 45-LED **RPM bar / shift light** around the display, with a configurable colour ramp, fill style, shift stages and flash.

**Warnings and indicators**
- Neutral, high beam, turn signals, oil pressure and oil temperature on dedicated LEDs, mirrored on screen.
- Oil-pressure logic that tells the normal key-on lamp from a real warning with the engine running.
- Battery voltage with low, not charging and overcharging warnings that ignore cranking dips.
- Oil temperature from an NTC sender, with open- and short-circuit detection.

**Phone**
- Incoming and missed calls with the caller's name, and texts from Messages, using Apple's notification service (ANCS).
- Clock set automatically from the phone (CTS) at every key-on.
- Decline a call from a handlebar button.
- Pairs once in iOS Bluetooth settings: **no app to install**.

**Everyday use**
- Odometer, two trip meters and maintenance reminders (oil, chain, valves, plugs), stored in FRAM so key-off never
  loses distance.
- Multiple screen layouts (Classic, Minimal, Performance, Night, Garage) and a two-button handlebar pod.
- Display and LEDs dim automatically with an ambient light sensor.
- Drives LED bar-end lights (running + turn) in step with the bike's flasher.
- Planned: firmware updates for both boards from the phone, relayed to the gauge over CAN.

## How it works

```mermaid
flowchart LR
    subgraph Bike
        C[Ignition coil]
        S[Wheel Hall sensor]
        W[Neutral · oil · high beam · turn switches]
        T[Oil temp sender]
    end
    P[iPhone]
    subgraph Brain["Brain (under the tank)"]
        B[STM32WB15<br>BLE + inputs]
        F[(FRAM<br>odometer, settings)]
    end
    subgraph Gauge["Gauge (cockpit)"]
        G[STM32U599<br>graphics]
        D[2.8&quot; round display]
        L[LED ring<br>RPM bar + indicators]
    end
    E[Bar-end lights]

    C & S & W & T --> B
    B <--> F
    P <-- BLE --> B
    B <-- "CAN, 4-wire cable" --> G
    G --> D & L & E
```

- **Brain:** an STM32WB15 Bluetooth module in a sealed aluminium tube. It reads every input, does the warning
  logic, keeps the odometer and settings in FRAM and talks to the phone. A CAN-FD controller sends the bike's state
  to the gauge 20–50 times a second.
- **Gauge:** an STM32U599 drives a 1000-nit 2.8" round IPS panel over 24-bit RGB, with graphics in external flash.
  A C-shaped ring board around the glass carries 51 addressable LEDs and the light sensor. It's housed in a 3.5"
  aluminium tube with a flat-cut bezel and lens, sealed for weather.
- **Link:** one 4-wire cable (12 V, ground, CAN high, CAN low). The bus runs classic CAN at 500 kbps with IDs chosen
  to leave room for an aftermarket ECU such as rusEFI or Speeduino. The protocol is in
  [`firmware/docs/can_protocol.md`](firmware/docs/can_protocol.md).

## Project status

| Part | State |
|---|---|
| Brain board | Rev A designed; PCB ordered |
| Brain firmware | Written and host-tested; not yet run on hardware |
| Gauge main board | Schematic drafted |
| Gauge LED ring board | Schematic and routed PCB drafted |
| Gauge housing | Being designed |
| Gauge firmware | Not started |

## Repository layout

```
firmware/                 Brain firmware (STM32CubeIDE project + hand-written modules)
  app/                    Hardware-independent modules: inputs, storage, warnings, BLE, CAN
  cb750_brain/            CubeIDE / CubeMX project for the STM32WB1MMC module
  bringup/                Self-test firmware and checklist for a newly built board
  tests/                  Host unit tests (run on a PC, no hardware)
  docs/                   CAN protocol, CubeMX settings
hardware/
  brain_revA/             Brain board: KiCad project, BOM, gerbers, wiring
  gauge_revA/             Gauge main board: KiCad project, display notes, housing concepts
  ring_revA/              Gauge LED ring board: KiCad project
```

## Getting started

**Hardware.** Open the KiCad 10 projects in `hardware/`. Each board folder has its own footprint library
(`custom.pretty`) and a `datasheets.md` listing the parts' datasheets (not included). Start with:
- [`hardware/brain_revA/HANDOFF.md`](hardware/brain_revA/HANDOFF.md): brain design decisions, pin map, input behaviour
- [`hardware/brain_revA/WIRING.md`](hardware/brain_revA/WIRING.md): connecting the brain to the bike
- [`hardware/gauge_revA/README.md`](hardware/gauge_revA/README.md): gauge, LED ring and housing

**Firmware.** Build `firmware/cb750_brain` with STM32CubeIDE; it needs ST's full BLE stack on the radio core
([setup notes](firmware/docs/cubemx_checklist.md)). See [`firmware/README.md`](firmware/README.md) for the module list.

**Tests.** The application logic builds and runs on a PC:

```sh
make -C firmware/tests          # Linux / macOS (with sanitizers)
make -C firmware/tests SAN=     # Windows (MinGW)
```

**Bringing up a new board:** [`firmware/bringup/CHECKLIST.md`](firmware/bringup/CHECKLIST.md).

## Adapting it to your bike

- **RPM:** wasted-spark twins and fours give one pulse per revolution per coil; pulses per revolution is a setting.
- **Speed:** any 3-wire Hall sensor and one or more magnets on the wheel; set the magnet count and tyre circumference.
- **Switches:** neutral and oil pressure expect switches to ground; high beam and turn inputs expect 12 V lamp feeds.
- **Oil temperature:** set up for the AEM 30-2012 sender; another NTC needs its curve in `firmware/app/inputs/analog.c`.
- Thresholds, maintenance intervals and units are settings, changeable from the gauge.

## Contributing

Issues and pull requests are welcome. Design notes and open questions live in the board READMEs above.

## License

[MIT](LICENSE), for the firmware and the hardware design files. ST's drivers and middleware under
`firmware/cb750_brain/Drivers`, `Middlewares` and `Utilities` keep ST's own license terms (in their file headers and `LICENSE.txt` files).
