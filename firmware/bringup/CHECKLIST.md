# Brain Rev A — bring-up checklist

Work through this list in order on each new board. Use one copy of the table at the end per board and fill it in
as you go.
Pins and test points are from `hardware/brain_revA/WIRING.md` (J1/J2 wiring) and `HANDOFF.md` sections 6 and 9:
Pins and test points are from `hardware/brain_revA/HANDOFF.md`, sections 6 and 9:
- J1 = harness pigtail, J2 = gauge pigtail, J3 = SWD (Tag-Connect TC2030).
- TP1 VIN_RP, TP2 +5V, TP3 +3V3, TP4/TP12 GND, TP5 UART_TX, TP10 CANH, TP11 CANL.

## What you need

- A bench supply with current limit, 0–16 V.
- A multimeter.
- An ST-LINK and a **TC2030-IDC** cable.
- A 3.3 V USB-serial adapter. Only its RX and GND are used.
- A signal generator (square wave). For RPM you also need a way to switch 12 V on and off (see step 7).
- Resistors for the oil-temperature input: 1.33 k, 710 Ω and 2.7 k (any 1 % parts close to these).
- Optional:
  - A USB-CAN adapter that does 500 kbps classic CAN.
  - A phone with **nRF Connect** (or any BLE scanner).

## 1. Before power (board unpowered)

- [ ] Inspect the board: no solder bridges on U4 (module), U5 (MCP2518FD), U12 (74LVC14) or the regulators.
  D1 and the electrolytics must be the right way round.
- [ ] Resistance from J1-1 to GND is not a short (should be > 1 kΩ once it settles).
- [ ] Resistance from TP2 (5 V) to GND and from TP3 (3.3 V) to GND is not a short.

## 2. First power (no firmware)

- [ ] Bench supply 12.0 V with a **50 mA** current limit, + to J1-1 and − to J1-2.
- [ ] Current settles and the supply stays out of current limit. Record the current.
- [ ] TP1 (VIN_RP) = supply minus about 0.0–0.1 V.
- [ ] TP2 = 5.00 V ± 0.1 V.
- [ ] TP3 = 3.30 V ± 0.05 V.
- [ ] Nothing gets warm. Check by finger, or with a thermal camera if you have one.
- [ ] Raise the current limit to 200 mA for the remaining steps.

## 3. SWD and the BLE stack (one time per board)

- [ ] Connect the ST-LINK to J3. In STM32CubeProgrammer, connect under reset. The target should read about 3.3 V
  and the device should be detected as STM32WB1x.
- [ ] Install FUS (if old) and `stm32wb1x_BLE_Stack_full_fw.bin` at **0x08022800** on CPU2 (`docs/cubemx_checklist.md`
  section 11). Then read the option bytes: **SFSA = 0x45**. The BLE check (step 4, check 9)
  fails without it.

## 4. Flash the bring-up firmware and read the report

- [ ] Wire the USB-serial adapter: its RX to **TP5** and its GND to TP4. Terminal at **115200 8N1**.
- [ ] Build the `BRINGUP_DEBUG` configuration (see `README.md` in this folder) and flash it over SWD.
- [ ] Reset. Checks 1-8 print at once; check 9 (BLE) and the RESULT line follow within a few seconds, then the live monitor starts.

Example report:

```
cb750 brain bring-up v1, built Dec  5 2026 10:00:00

==== cb750 brain bring-up v1 ====
  [PASS] Clocks    HSE ok, LSE ok 32768.004 Hz (+0 ppm)
  [PASS] VDDA 3V3  3301 mV (limits 3200-3400)
  [PASS] VIN       11968 mV (limits 9000-16000) - compare with a meter at J1
  ...
  [....] BLE       waiting for the stack to start advertising
  [PASS] BLE       advertising (look for CB750 in nRF Connect)
RESULT: PASS (1 warning). LED on.
```

What each check means, with its LED blink code (the LED blinks this many times if it's the first failure):

| # | Check | Pass when | If it fails, look at |
|---|---|---|---|
| 1 | Clocks | Both crystals run; the 32.768 kHz crystal is within ±500 ppm | 32 MHz HSE and 32.768 kHz LSE crystals and their load caps, CubeMX RCC settings |
| 2 | VDDA 3V3 | 3.20–3.40 V, measured inside the MCU | AP2112K, TP3 with a meter |
| 3 | VIN | 9–16 V. **Also check it against your meter at J1-1: within ±0.2 V.** | 100 k / 22 k divider and its 100 nF cap, PA9 |
| 4 | FRAM | ID correct; write, read back and restore at 0x7F00–0x7FFF | FM25V02A FRAM, PB4 chip select, SPI1 lines (PA5/PA6/PA7) |
| 5 | Flash | JEDEC ID correct; erase, program and read back the last 4 KB sector (reserved for this test, left erased) | W25Q128, PB5 chip select |
| 6 | CAN ctrl | MCP2518FD reset, 40 MHz oscillator ready, SPI register test, RAM init, internal loopback frame | 40 MHz crystal, PA4 chip select, U5 supply. The log line says which stage failed. |
| 7 | CAN INT | nINT (PA12) goes low when the loopback frame arrives | PA12 trace and its 10 k pull-up |
| 8 | CAN bus | Test frame 0x150 is acknowledged (transmit error count stays 0). **WARN (not FAIL) when nothing else is on the bus.** | Transceiver, J2-3/4, termination, see step 8 |
| 9 | BLE | The wireless stack starts and advertises (as **CB750**, the normal name) within 5 s of the other checks finishing. The LED blinks at 1 Hz while it waits. | CPU2 stack installed (step 3), RF parts near U4 |

- [ ] All checks PASS. CAN bus may show WARN if no adapter is connected yet.
- [ ] VIN in the report is within ±0.2 V of the meter reading at J1-1. Repeat at 13.5 V and 14.5 V.
- [ ] LED: solid on means pass; N blinks then a pause means check N failed first.

## 5. Live monitor

Four times a second the firmware prints one line:

```
VIN 12.61V VDDA 3.30V OILT OPEN AUX 0.00V | N0 OIL0 HI0 L0 R0 INT0 | SPD 0.00Hz #0 RPM 0.00Hz #0
```

`N` (neutral), `OIL` (oil pressure low), `HI` (high beam), `L` and `R` (turn signals) and `INT` show **1 when
active**, already corrected for the inverting buffers. `SPD` and `RPM` show the input frequency and the number of
edges counted since reset. Every 5 s it also prints the CAN error counters (`CAN TEC n REC n`).

## 6. Switch and lamp inputs

| Do this | Expect |
|---|---|
| J1-5 (neutral) open | `N0` |
| J1-5 to GND | `N1` |
| J1-13 (oil pressure switch) open | `OIL0` |
| J1-13 to GND | `OIL1` |
| J1-6 (high beam) to +12 V | `HI1` (back to `HI0` when removed) |
| J1-14 (turn L) to +12 V | `L1` |
| J1-7 (turn R) to +12 V | `R1` |
| J1-6 / 14 / 7 at 9 V and 15 V | Still reads 1 (the bike's voltage range) |
| J1-14 and J1-7 switched at ~1.5 Hz | `L` / `R` follow the flashing |

- [ ] All of the above, and **no other input changes** when one is switched (that would mean a short between
  adjacent pins).

## 7. Speed and RPM inputs

Speed (J1-4). The input has a 4.7 k pull-up to the sensor 5 V supply; the sensor pulls it to ground.
- [ ] J1-12 measures 5.0 V. This is the sensor supply, through a 100 mA PTC.
- [ ] Signal generator square wave 0–5 V into J1-4 (or an open-collector output to GND):

| Frequency | Expect `SPD` | Equivalent road speed (2040 mm tyre) |
|---|---|---|
| 10 Hz | 10.00 Hz | 1 magnet: 46 mph · 8 magnets: 5.7 mph |
| 100 Hz | 100.00 Hz | 8 magnets: 57 mph |
| 500 Hz | 500.00 Hz | 8 magnets: 285 mph (beyond anything real) |

- [ ] The `#` count goes up by exactly one per pulse. Check with single pulses, or a burst of a known count.
- [ ] With the Hall sensor itself connected: pass a magnet by it and the count goes up by one each time.
  Try both magnet poles; only one triggers it.

RPM (J1-3 = coil negative, J1-11 = its ground). This input drives an opto LED and needs roughly 12 V pulses.
- [ ] Switch 12 V on and off into J1-3, with J1-11 to GND (for example a logic-level MOSFET or relay driven by the
  signal generator):

| Frequency | Expect `RPM` | Engine speed (1 pulse/rev) |
|---|---|---|
| 16.7 Hz | 16.67 Hz | 1000 rpm |
| 100 Hz | 100.00 Hz | 6000 rpm |
| 167 Hz | 166.67 Hz | 10000 rpm |

- [ ] The count goes up by one per pulse at each frequency (no doubles from ringing).

## 8. Analog inputs

Oil temperature (J1-15 to GND). With nothing connected it should read `OILT OPEN`.

| Resistor J1-15 to GND | Expect |
|---|---|
| none | `OPEN` |
| 2.7 k | ~2700R, about 60 °C |
| 1.33 k | ~1330R, about 80 °C |
| 710 Ω | ~710R, about 100 °C |
| wire (0 Ω) | `SHORT` |

AUX (J1-10).
- [ ] 0 V → `AUX 0.00V`.
- [ ] 1.65 V → about 1.65 V.
- [ ] 3.3 V → about 3.30 V.
- [ ] 12 V → clamps at about 3.3 V. It's protected, and nothing should get warm.

VIN.
- [ ] Sweep the supply 9 → 15 V. `VIN` follows the meter within ±0.2 V.
- [ ] Below about 6 V the board browns out cleanly.
- [ ] When the supply comes back up, the report prints again and the board restarts normally.

## 9. CAN bus

The brain is one terminated end of the bus, so the adapter (or the gauge) must provide the other 120 Ω.
- [ ] Unpowered: resistance between TP10 (CANH) and TP11 (CANL) is about 120 Ω with the board alone, and about
  60 Ω with the adapter's termination switched on.
- [ ] USB-CAN adapter on J2-3 (CANH) and J2-4 (CANL), with GND to J2-2, at **500 kbps, classic CAN**.
- [ ] The adapter sees ID **0x150** once a second. The last byte counts up.
- [ ] The log line `CAN TEC 0 REC 0` stays at 0. With no adapter connected, TEC climbs and the board reports
  error-passive. That's normal.
- [ ] Send a frame from the adapter with an ID in **0x120–0x13F** (the brain's receive filter), e.g. 0x120 with
  8 bytes. The log prints `CAN RX 0x120 [8] …`.
- [ ] Reset with the adapter connected: check 8 (CAN bus) now reports PASS.

## 10. BLE

- [ ] nRF Connect (or another BLE scanner) lists **CB750**.
- [ ] The signal reads around −50 to −70 dBm at 1 m.
- [ ] Repeat with the board inside the enclosure.

## 11. Done

- [ ] Flash the normal firmware.
- [ ] Note any rework in the board record below.

---

## Board record

| Item | Board 1 | Board 2 |
|---|---|---|
| Date / serial | | |
| Idle current at 12 V (no firmware) | | |
| TP1 / TP2 / TP3 | | |
| Report: all PASS? (list WARN/FAIL) | | |
| LSE error (ppm) | | |
| VIN reported vs meter at 12.0 / 13.5 / 14.5 V | | |
| Inputs N / OIL / HI / L / R | | |
| SPD 10 / 100 / 500 Hz | | |
| RPM 16.7 / 100 / 167 Hz | | |
| OILT 2.7k / 1.33k / 710 | | |
| AUX 1.65 V | | |
| CAN: 0x150 seen, RX printed, TEC 0 | | |
| BLE visible, RSSI at 1 m | | |
| Rework / notes | | |
