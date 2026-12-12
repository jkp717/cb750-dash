# Brain Rev A — wiring

The brain has two soldered pigtails, ending in three inline **Deutsch DTM** connectors:

| Connector | Pigtail | Wires | Carries | Goes to |
|---|---|---|---|---|
| **J1A**, 8-pin DTM | J1 | 8 | Power, grounds, ignition, engine switches and sender | Main harness, engine side |
| **J1B**, 6-pin DTM | J1 | 6 | Lamp feeds, speed sensor, AUX | Main harness, front (headlight shell, front wheel) |
| **J2**, 4-pin DTM | J2 | 4 | 12 V, GND, CAN | Gauge |

Pad numbers are the board's. The KiCad schematic is the source of truth; if this file disagrees with it, the
schematic wins. How the firmware reads each signal (levels, pull-ups, sensor curves): `HANDOFF.md` section 9.

## Why this split

- **Power and both grounds share J1A**, so the brain can never have power with a missing ground, which would push
  current backwards through the input protection. Unplugging J1A turns everything off cleanly.
- **Each connector serves one part of the bike:** J1A branches to the coils and engine switches, J1B runs to the
  headlight shell (lamp feeds) and the front wheel (speed sensor).
- **J1B carries only small signal currents**; the up-to-3 A gauge feed stays on J1A.
- **RPM+ (coil spikes ~200–400 V)** sits in a corner of J1A next to RPM−, and the oil temp sender (the most
  noise-sensitive input) in the opposite corner.
- The speed sensor's black ground wire goes to the bike's main ground point (see "Grounding"), so it needs no pin.

## Hookup table

Fill in the colour column as you build the harness. Cavity numbers are moulded on the DTM housings; check the
corner rule above (RPM+ next to RPM−, oil temp far from RPM+) on your housing before crimping.

### J1A — 8-pin DTM (power and engine)

| Cavity | Brain pad | Signal | Net | Connect to on the bike | Colour |
|---|---|---|---|---|---|
| 1 | J1-15 | Oil temp | OILT_IN | AEM 30-2012 sender (NTC to engine ground, tee at the oil-pressure-switch port) | |
| 2 | J1-13 | Oil pressure | OILP_IN | Oil pressure switch wire (closes to ground at **low** pressure) | |
| 3 | J1-11 | RPM− | RPM_IN_N | Engine ground near the coil (or where the ignition module grounds) | |
| 4 | J1-3 | RPM+ | RPM_IN_P | Negative terminal of one ignition coil (either coil of the wasted-spark pair) | |
| 5 | J1-2 | GND | GND | Main ground point | |
| 6 | J1-1 | +12 V ignition | VIGN_IN | Switched ignition supply (live with the key on); carries up to ~3 A | |
| 7 | J1-9 | GND | GND | Main ground point (second wire) | |
| 8 | J1-5 | Neutral | NEUTRAL_IN | Neutral switch wire (closes to ground in neutral) | |

### J1B — 6-pin DTM (lamps and speed sensor)

| Cavity | Brain pad | Signal | Net | Connect to on the bike | Colour |
|---|---|---|---|---|---|
| 1 | J1-14 | Turn L | TURNL_IN | Left turn-lamp feed (+12 V while lit) | |
| 2 | J1-7 | Turn R | TURNR_IN | Right turn-lamp feed (+12 V while lit) | |
| 3 | J1-6 | High beam | HIBEAM_IN | High-beam lamp feed (+12 V when on) | |
| 4 | J1-4 | Speed | SPEED_IN | Hall sensor output (yellow); pulled up to 5 V on the board | |
| 5 | J1-12 | Sensor 5 V | SENS_5V | Hall sensor supply (red). **Output** from the brain, 100 mA PTC | |
| 6 | J1-10 | AUX | AUX_IO_IN | Spare: 0–3.3 V analog or 12 V logic. Leave a sealing plug in the bike side until used | |

Speed sensor black wire: to the main ground point, not through J1B.

### J2 — 4-pin DTM (gauge)

| Cavity | Brain pad | Signal | Connect to at the gauge | Colour |
|---|---|---|---|---|
| 1 | J2-1 | GAUGE_12V | Gauge +12 V (through the brain's 3 A F3; also feeds the bar-end lights) | |
| 2 | J2-2 | GND | Gauge ground | |
| 3 | J2-3 | CANH | Gauge CANH (twist with CANL) | |
| 4 | J2-4 | CANL | Gauge CANL | |

The brain terminates its end of the CAN bus; the gauge terminates the other.

### Connector genders (suggested)

Put **sockets (DTM06 plug) on whichever side supplies power**, so no live pins are exposed when unplugged:
- J1A and J1B: bike side DTM06 (sockets), brain pigtail DTM04 (pins). The bike's +12 V and lamp feeds stay shrouded.
- J2: brain pigtail DTM06 (sockets), gauge side DTM04 (pins), since the brain feeds the gauge.

Use size 20 contacts rated for the wire: the J1 pigtail is 22 AWG, and common size 20 contacts are listed for
16–20 AWG, so check the contact's wire range. Fill unused cavities with sealing plugs.

## Board pads

**J1** (14 wires, 22 AWG): two staggered rows of 7 solder pads, 1–7 nearest the board edge, 9–15 on the far row.
The footprint skips the numbers 8 and 16. **J2** (4 wires, 20 AWG): pads 1–4 as in the J2 table.

## Grounding on the bike

Run each ground as its own wire to **one ground point** (star ground): battery negative, or a stud bonded straight
to it. Don't join the wires at the brain end, so current in one ground wire can't shift the voltage another sees.

```
Brain J1A-5 (J1-2)  GND ───┐
Brain J1A-7 (J1-9)  GND ───┤
Brain J1A-3 (J1-11) RPM− ──┼──► one ground point (battery negative, or a stud next to it)
Speed sensor black ────────┘
```

- **J1-2 and J1-9 (GND):** run both. Together they carry the brain's current plus the gauge and bar-end feed
  (up to ~3 A).
- **RPM−:** the common point is fine; better still, land it where the ignition module grounds, since the coil
  current returns there. On the board RPM− only connects to the opto LED, not to the brain's ground; don't join it
  to the GND wires at the brain end, or ignition noise gets into the brain's ground.
- **Speed sensor black wire:** same point as the brain's GND (it's a sensor ground, not a noise source).
- **Connections:** ring terminals on clean bare metal, star washer, a little dielectric grease. Avoid painted
  surfaces and random frame bolts. Clean the factory ground connections; on an old bike they're often corroded.
- **Engine-to-frame ground:** the oil temp sender, neutral switch and oil pressure switch ground through the engine
  case. A poor engine ground shifts the oil temp reading and can make the neutral and oil lights flicker. Make sure
  the engine ground strap is clean and tight.
