# Brain Rev A — wiring pinout

The two pigtails that leave the brain: **J1** to the bike harness and **J2** to the gauge.
Pin numbers are the board pad numbers. The KiCad schematic is the source of truth; if this file
disagrees with it, the schematic wins.

How each signal is read by the firmware (levels, pull-ups, sensor curves): `HANDOFF.md` section 9.

## J1 — bike harness (14 wires, 22 AWG; pads 8 and 16 unused)

| Pin | Signal | Net | Connect to on the bike | Notes |
|---|---|---|---|---|
| 1 | +12 V ignition | VIGN_IN | Switched ignition supply (live with the key on) | Powers the brain and feeds the gauge (J2-1), so it carries up to ~3 A. Not an always-on battery feed. |
| 2 | GND | GND | Battery negative / frame ground | |
| 3 | RPM+ | RPM_IN_P | Negative terminal of one ignition coil | Either coil of the wasted-spark pair (1 pulse per crank revolution). Protected input; tolerates coil-negative spikes. |
| 4 | Speed | SPEED_IN | Hall sensor output (yellow) | Front-wheel sensor; pulled up to 5 V on the board. |
| 5 | Neutral | NEUTRAL_IN | Neutral switch wire | Switch closes to ground in neutral. |
| 6 | High beam | HIBEAM_IN | High-beam lamp feed | +12 V when the high beam is on. |
| 7 | Turn R | TURNR_IN | Right turn-lamp feed | +12 V while the lamp is lit (flashes from the bike's flasher). |
| 9 | GND | GND | Engine / frame ground | Second ground. |
| 10 | AUX | AUX_IO_IN | Not connected (spare) | Analog 0–3.3 V or 12 V logic input; unused for now. |
| 11 | RPM− | RPM_IN_N | Engine ground near the coil | Return for the RPM input (opto-isolated). |
| 12 | Sensor 5 V | SENS_5V | Hall sensor supply (red) | **Output** from the brain, 5 V, 100 mA PTC-protected. The sensor's black wire goes to ground. |
| 13 | Oil pressure | OILP_IN | Oil pressure switch wire | Switch closes to ground at **low** pressure (stock switch). |
| 14 | Turn L | TURNL_IN | Left turn-lamp feed | +12 V while the lamp is lit. |
| 15 | Oil temp | OILT_IN | AEM 30-2012 sender | NTC to engine ground, in a tee at the oil-pressure-switch port. |

## J2 — gauge (4 wires, 20 AWG)

| Pin | Signal | Net | Connect to at the gauge | Notes |
|---|---|---|---|---|
| 1 | GAUGE_12V | GAUGE_12V | Gauge +12 V input | From J1-1 through a 3 A slow-blow fuse on the brain. Also feeds the bar-end lights through the gauge. |
| 2 | GND | GND | Gauge ground | |
| 3 | CANH | CANH | Gauge CANH | Twist with CANL. |
| 4 | CANL | CANL | Gauge CANL | The brain terminates its end of the bus; the gauge must terminate the other end. |
