# Brain enclosure end caps

3D-printed end caps for the Hammond 1455D801 tube. Each one replaces Hammond's bezel and end plate.

| File | What |
|---|---|
| `endcap_j1.py` | Parametric CadQuery model of the J1-end cap. Run it to regenerate the files below. |
| `endcap_j1_ring.stl`, `.step` | Ring (bezel): print this, or one of the mounting rings below. |
| `endcap_j1_ring_m5_feet_both_sides.stl`, `.step` | Ring with an M5 mounting foot each side. Fits either end. |
| `endcap_j1_ring_m5_foot_one_side.stl`, `.step` | Ring with one M5 mounting foot, on the right seen from outside the J1 end. |
| `endcap_j1_body.stl`, `.step` | C-shaped body of the cap: print this. |
| `endcap_j1_top.stl`, `.step` | Removable top piece of the cap: print this. |
| `endcap_j1_spacer.stl`, `.step` | Wire spacer, tied to the board: print this. |
| `endcap_j1_assembly.step` | All four parts in place, for viewing in CAD. |
| `endcap_j2.py` | CadQuery model of the J2-end cap (same design as J1; its notes list the differences). Imports `endcap_j1.py`. |
| `endcap_j2_ring.stl`, `.step` | J2-end ring, plain. Identical to `endcap_j1_ring`. |
| `endcap_j2_ring_m5_foot_one_side.stl`, `.step` | J2-end ring with one M5 mounting foot, on the left seen from outside the J2 end. |
| `endcap_j2_body.stl`, `endcap_j2_top.stl`, `endcap_j2_spacer.stl` (and `.step`) | J2-end cap body, top piece and spacer. |
| `endcap_j2_assembly.step` | J2-end parts in place, for viewing in CAD. |

## Rings and mounting feet

All the rings have the same outline and thickness, because both caps use the same tube and the same plate thickness (7.7 mm). So a plain ring or a two-foot ring fits either end.

**Mounting feet** (for M5 socket-head bolts going down into a bracket or plate under the enclosure):
- 13 mm long out from the ring's side, 6 mm thick, flush with the ring's bottom and running its full depth (12.3 mm), with a 1.5 mm gusset up the ring's side.
- 5.5 mm hole, 6.5 mm out from the ring's side, leaving 3.75 mm of wall beyond it. An 8.5 mm head clears the gusset.
- The two-foot ring is 72.6 mm wide, a one-foot ring 59.6 mm.

**One-foot rings:** the J1 and J2 versions are mirror images, not the same part. Each puts its foot on the same side of the box (board Y above 119.15, i.e. the side away from the BLE module), so one bracket along that side takes both bolts. At the J2 end that also keeps the bolt away from the antenna.

## J1 cap

Four parts, laid out like Hammond's own end: a ring (the bezel) over the tube end, a cap plate inside it in two pieces (the C-shaped body and the top piece), and a spacer on the board.

**Ring** (the bezel):
- 46.6 × 27.1 mm: Hammond's bezel outline (44.6 × 25.1 mm) grown 1 mm each side, for strength in ASA. A 3 mm skirt, 1.9 mm thick, fits over the tube end.
- A 1.6 mm web sits between the tube end and the cap. Its opening matches the tube's inside, with bosses round the two tube screws. The board's edge stops against it.
- A 2.5 mm wall round the cap's edge (1.4 mm at the notches for the cap's bulges at the tube screws), flush with the cap's outer face. It holds the cap pieces in place sideways and up and down, and covers the top piece's screw heads.
- The tube screws pass through the cap and then the web, so tightening them clamps cap and ring to the tube, as on Hammond's end. Hammond's bezel is 1.4 mm web, 1.1 mm wall and 0.9 mm skirt; these are thicker for ASA.
- Or use one of the mounting rings above: same ring with M5 feet.
- **The ring is a closed loop round the wire bundle.** Thread it onto the bundle before soldering the wires to J1, or before pinning them into the plug. After that it stays on the harness: when the cap is off, it slides loose along the wires.

**Cap body** (C-shaped):
- A 7.7 mm plate, 41.3 × 21.8 mm, sitting in the ring on its web. Two countersunk holes take Hammond's screws into the tube's screw channels.
  - The screw holes are counterbored above the countersinks. The screw heads sit 4.65 mm below the plate's outer face (the countersinks' tops are 3.05 mm above its inner face), so the screws reach about 1.6 mm less far into the tube than through Hammond's plate: Hammond's 8 mm screws still bite about 3.3 mm into the screw channels. 10 mm screws of the same type bring that back to about 5 mm. The counterbores (6.3 mm) are fully enclosed: the plate's side edge has a round bulge at each screw (1.1 mm proud) leaving a 0.8 mm wall round the counterbore, and the bulge sits in a matching notch in the ring's wall.
- **Grommet seat:** the lower half of the seat for a standard rubber grommet: 5/16" ID × 5/8" OD, for a 7/16" hole in a 1/16" panel (e.g. Lawson 3430).
  - The grommet's inner flange won't fit above the spacer, so it sits in a pocket inside the thick plate. From the outside in: a 1/16" outer web with an 11.7 mm hole for the grommet (7/16" is 11.1 mm; 11.2 mm printed too tight), the pocket, then a 2.6 mm inner web with an 8.6 mm hole (the grommet's 7.9 mm bore plus 0.7 mm) on the same centre.

**Spacer** (a separate part, not joined to the cap):
- 10.6 × 3.5 mm (trough bottom 3.5 mm above the board). It sits on the top of the board, 6 mm in from the board's edge, and reaches 1.6 mm past the edge, through the ring's web, to the cap's inner face. The cable tie holds it to the board. Because it isn't part of the cap, the cap comes off without cutting the tie.
  - It spans the full width between J1's two cable-tie slots, with its sides flush with the slots' inner edges, so each strap rises straight up against it.
  - It stops 1.2 mm short of the pads.
- **Funnel:** the spacer's top guides the wires into the grommet while supporting them.
  - At the plate it is a half-pipe with the grommet bore's radius and axis.
  - Towards the pads it opens out to a shallow trough (radius 8 mm).
  - The trough bottom stays level with the bore bottom all the way, and the far end is rounded where the wires bend down to the pads.
  - The side walls have one flat top, level with the top at the far end, where the funnel is widest and leaves a 0.9 mm rim. That puts the wall tops 1.3 mm above the trough bottom.
- **Lips:** one on each side of the spacer (0.9 mm thick, sticking out 1.2 mm), just past the far end of the tie slot. They stop the strap sliding towards the pads; the end of the tie slot stops it at the other end.

**Top piece:**
- Everything above the grommet's centre line, as wide as the grommet pocket (16.5 mm). It holds the upper half of the grommet.
- It's a T: a crossbar along the top edge sits on shoulders of the body.
- **Screws:** two M2.6 × 10 round-head Phillips screws go down through the ends of the crossbar and thread straight into 2.2 mm pilot holes in the body. No inserts.
  - The pilot holes run down the middle of the plate's thickness and take screws up to 12 mm long.
  - The heads sit in 5.4 mm counterbores, 2.2 mm deep, so they end up about 0.2 mm below the top edge, under the ring's wall. This assumes a 5.0 mm × 2.0 mm head: measure yours and set `JOIN_HEAD_D` and `JOIN_HEAD_H`. The inner web is 2.6 mm to leave 1.15 mm walls either side of the counterbores.
  - The ring now also holds the top piece in, so these screws mostly hold the two cap pieces together while you fit them.
  - For M2.3 or M3 screws, change `JOIN_PILOT_D` (about 1.9 mm for M2.3, 2.5 mm for M3) and `JOIN_CLEAR_D`.
- **Lap joint:** only on the vertical faces, up both slot walls and up both ends of the crossbar. The inner half of the top piece reaches 1 mm further sideways, under a flap on the outer half of the body, so the joint line steps halfway through the plate. The shoulders and the slot bottom are plain.
  - When the tube screws pull the body onto the ring and tube, the flaps press the top piece onto the ring's web, squeezing the joint shut. The lap face has no designed clearance for this; if it doesn't clamp on your print, raise `LAP_PRELOAD` (e.g. 0.1) so the top piece stands slightly proud into the flaps.
  - It helps seal the joint: there is no straight path through.
  - All the lap faces run up and down, so the top piece drops straight in and lifts straight out.
  - From outside, the joint line follows the slot edge; on the inner face it is 1 mm further out.
- 0.1 mm clearance to the body on every other face.

**Taking the cap off without de-pinning the plug:**
1. Remove the two tube screws and slide the ring and cap off the tube end.
2. Pull the cap out of the ring. Remove the two screws on the top edge and lift off the top piece.
3. Lift the grommet, still on the wires, up out of the C, and drop the body off the wires through the C's opening.

The spacer and cable tie stay on the board; the ring stays loose on the harness.

**Assembly.** The tie slots end up about 1–4 mm inside the tube, so tie the wires before the board goes in:
1. Thread the ring onto the bundle (outer face towards the plug). Solder the wires to J1, and put the grommet on the bundle.
2. Put the spacer on the board between the tie slots, with its near end 1.6 mm past the board's edge and the lips towards the pads. Lay the wires in its funnel.
3. Pass a 2.5 mm cable tie down through one slot, under the board, and up through the other. Pull it tight over the wires, between the lips and the board's edge. The tie holds the spacer down.
   - Put the tie head on top. Under the board there is only 2 mm.
4. Lay the bundle in the body: the grommet in its lower seat. Fit the top piece with its two screws.
5. Slide the board into the lowest slot from the J1 end until its edge is at the tube end.
6. Slide the ring onto the tube end, push the cap into it, and fit the tube screws through cap and ring.

Things to check:
- **Grommet flange thickness:** 3.2 mm is assumed. Measure your grommet and set `GROMMET_FLANGE_T` and the other `GROMMET_*` values.
- **Seal:** 14 × 22 AWG make a bundle of about 5.5–7 mm, loose in the 7.9 mm bore. A grommet on loose wires keeps out splash and dirt, but water can wick between the wires. For a better seal, put a sleeve of heat shrink over the bundle where it passes through, to bring it up to about 8 mm.

**Printing.** ASA, PC or nylon. Turn on bridging in the slicer:
- Print the body and top piece with the outer face down. The inner web bridges over the grommet pocket. The top piece's screw counterbores print as short sideways overhangs. No supports.
- Print the ring with the outer face down. The web overhangs inwards by up to about 3 mm at the sides; use supports from the build plate under it if your printer can't manage that. On the mounting rings the feet and gussets print flat on the plate with the ring, and the bolt holes run sideways (round holes printed on their side: check the M5 fits, or drill to 5.5 mm).
- Print the spacer with the board side down.

**Checked against** Hammond's 1455D801 STEP and the KiCad board (`../cb750_brain.kicad_pcb`), with the board in the lowest slot and its edge at the tube end:
- no overlaps between the ring, the body, the top piece, the spacer, the tube and the board;
- spacer 0.05 mm above the board;
- only the tie slots under the spacer and lips.

The PCB has only 3 component 3D models, so component clearance was checked from footprint pads.

## J2 cap

The same design as the J1 cap (ring, C-shaped body, removable top piece, tied spacer); `endcap_j2.py` reuses `endcap_j1.py`'s ring, tube-screw holes and plate, so only the differences are listed here.

- **J2:** 4 wires (20 AWG), centred 8.85 mm left of the tube's centre seen from outside; tie slots 9 mm apart; pads 7.7 mm in from the board edge.
- **Grommet:** sold as 5/16" (the panel hole size). Assumed 3/16" (4.76 mm) bore and 1/2" (12.7 mm) OD, with the same flanges and groove as J1's grommet. Panel hole 8.5 mm (5/16" plus the 0.6 mm J1's hole needed), back hole 5.5 mm. Measure yours and set the `GROMMET_*` values in `endcap_j2.py`.
- **Grommet position:** 2.85 mm right of J2's centre (X −6.0), so its pocket stays 1 mm clear of the left tube screw's counterbore. Same height rule as J1: the bore bottom is level with the spacer's trough.
- **Spacer:** 7.6 mm wide (flush with J2's tie slots), 3.5 mm trough height, 5.5 mm long (1 mm short of the pads), lips as on J1. The funnel runs at an angle, from the grommet bore at the cap to J2's centre at the far end (radius 6 mm there); the wall tops are 0.75 mm above the trough. Between the board edge and the cap it is widened to the right, under the moved bore.
- **Top piece:** one M2.6 join screw, on the right (X +3.65). A left one has no room: its pilot would run into the left tube screw's counterbore. The crossbar's left end sits on its shoulder under a lap flap, and the ring's wall holds the top piece in.
- **Antenna:** the BLE module's antenna is behind the right half of this cap. Keep metal away from it: the one-foot ring's foot is on the left. The join screw is about 1 cm from the module; a nylon M2.6 screw avoids any doubt, or leave it out.
- **Board length:** the board is 78 mm long and the tube 80 mm. With the board against the J1 ring, its J2 edge is 2 mm inside the tube, so the J2 spacer ends 2 mm short of the J2 cap. The wires are still supported by the spacer and the grommet; the board can move up to 2 mm lengthways.

Assembly, taking it off and printing are as for J1.

**Board-to-tube clearance:** C6 and the fuse F3 are 1.1 mm from the tube's side walls, 0.5 mm with the board pushed fully sideways in its slot (it cannot go further). Put a strip of polyimide (Kapton) tape along the inside of each side wall, above the slot, the full length of the tube, as insulation against rubbing through the conformal coat and anodising.

Hammond's model is not in this repo (see `../datasheets.md`). To regenerate the parts: `pip install cadquery`, then `python endcap_j1.py` and `python endcap_j2.py`.
