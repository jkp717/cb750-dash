# Brain enclosure end caps

3D-printed end caps for the Hammond 1455D801 tube. Each one replaces Hammond's bezel and end plate.

| File | What |
|---|---|
| `endcap_j1.py` | Parametric CadQuery model of the J1-end cap. Run it to regenerate the files below. |
| `endcap_j1_body.stl`, `.step` | C-shaped body: print this. |
| `endcap_j1_top.stl`, `.step` | Removable top piece: print this. |
| `endcap_j1_spacer.stl`, `.step` | Wire spacer, tied to the board: print this. |
| `endcap_j1_assembly.step` | All three parts in place, for viewing in CAD. |

The J2-end (antenna) cap is not designed yet.

## J1 cap

**Body** (C-shaped):
- The plate has the bezel's outline. A 3 mm skirt fits over the tube end. Two countersunk holes take Hammond's screws into the tube's screw channels.
- **Grommet seat:** the lower half of the seat for a standard rubber grommet: 5/16" ID × 5/8" OD, for a 7/16" hole in a 1/16" panel (e.g. Lawson 3430).
  - The grommet's inner flange won't fit above the spacer, so it sits in a pocket inside a thicker plate (7.7 mm). From the outside in: a 1/16" outer web with an 11.7 mm hole for the grommet (7/16" is 11.1 mm; 11.2 mm printed too tight), the pocket, then a 2.6 mm inner web with an 8.6 mm hole (the grommet's 7.9 mm bore plus 0.7 mm) on the same centre.
  - The screw holes are counterbored, so the tube screws still reach as far into the tube.

**Spacer** (a separate part, not joined to the cap):
- 10.6 × 3.5 × 6 mm (trough bottom 3.5 mm above the board). It sits on the top of the board inside the tube, against the cap's inner face, and the cable tie holds it to the board. Because it isn't part of the cap, the cap comes off without cutting the tie.
  - It spans the full width between J1's two cable-tie slots, with its sides flush with the slots' inner edges, so each strap rises straight up against it.
  - It stops 1.2 mm short of the pads.
- **Funnel:** the spacer's top guides the wires into the grommet while supporting them.
  - At the plate it is a half-pipe with the grommet bore's radius and axis.
  - Towards the pads it opens out to a shallow trough (radius 8 mm).
  - The trough bottom stays level with the bore bottom all the way, and the far end is rounded where the wires bend down to the pads.
  - The side walls have one flat top, level with the top at the far end, where the funnel is widest and leaves a 0.9 mm rim. That puts the wall tops 1.3 mm above the trough bottom.
- **Lips:** one on each side of the spacer (0.9 mm thick, sticking out 1.2 mm), just past the far end of the tie slot. They stop the strap sliding towards the pads. The plate's inner face closes the near end, so each strap runs in a 3.2 mm channel (for a 2.5 mm tie).

**Top piece:**
- Everything above the grommet's centre line, as wide as the grommet pocket (16.5 mm), including the top strip of the skirt. It holds the upper half of the grommet.
- It's a T: a crossbar along the top edge sits on shoulders of the body.
- **Screws:** two M2.6 × 10 round-head Phillips screws go down through the ends of the crossbar and thread straight into 2.2 mm pilot holes in the body. No inserts.
  - The pilot holes run down the middle of the plate's thickness and take screws up to 12 mm long.
  - The heads sit in 5.4 mm counterbores, 2.2 mm deep, so they end up about 0.2 mm below the top edge. This assumes a 5.0 mm × 2.0 mm head: measure yours and set `JOIN_HEAD_D` and `JOIN_HEAD_H`. The inner web was thickened by 1 mm to leave 1.15 mm walls either side of the counterbores.
  - For M2.3 or M3 screws, change `JOIN_PILOT_D` (about 1.9 mm for M2.3, 2.5 mm for M3) and `JOIN_CLEAR_D`.
- **Lap joint:** only on the vertical faces, up both slot walls and up both ends of the crossbar. The inner half of the top piece reaches 1 mm further sideways, under a flap on the outer half of the body, so the joint line steps halfway through the plate. The shoulders and the slot bottom are plain.
  - When the tube screws pull the body onto the tube, the flaps press the top piece against the tube end, squeezing the joint shut. The lap face has no designed clearance for this; if it doesn't clamp on your print, raise `LAP_PRELOAD` (e.g. 0.1) so the top piece stands slightly proud into the flaps.
  - It helps seal the joint: there is no straight path through.
  - All the lap faces run up and down, so the top piece drops straight in and lifts straight out.
  - From outside, the joint line follows the slot edge; on the inner face it is 1 mm further out.
- 0.1 mm clearance to the body on every other face.

**Taking the cap off without de-pinning the plug:**
1. Remove the two tube screws and the two screws on the top edge, and lift off the top piece.
2. Lift the grommet, still on the wires, up out of the C. The grommet doesn't need slitting.
3. Slide the body off the tube end along the wires, then drop it off them through the C's opening.

The spacer and cable tie stay on the board.

**Assembly.** The tie slots end up about 1–4 mm inside the tube, so tie the wires before the board goes in:
1. Solder the wires to J1, and put the grommet on the bundle.
2. Put the spacer on the board between the tie slots, with its near end flush with the board's edge and the lips towards the pads. Lay the wires in its funnel.
3. Pass a 2.5 mm cable tie down through one slot, under the board, and up through the other. Pull it tight over the wires, between the lips and the board's edge. The tie holds the spacer down.
   - Put the tie head on top. Under the board there is only 2 mm.
4. Lay the bundle in the body: the grommet in its lower seat. Fit the top piece with its two screws.
5. Slide the board into the lowest slot from the J1 end until the cap seats on the tube, then fit the tube screws. The cap's inner face should meet the board's edge and the spacer's near end.

Things to check:
- **Grommet flange thickness:** 3.2 mm is assumed. Measure your grommet and set `GROMMET_FLANGE_T` and the other `GROMMET_*` values.
- **Seal:** 14 × 22 AWG make a bundle of about 5.5–7 mm, loose in the 7.9 mm bore. A grommet on loose wires keeps out splash and dirt, but water can wick between the wires. For a better seal, put a sleeve of heat shrink over the bundle where it passes through, to bring it up to about 8 mm.

**Printing.** ASA, PC or nylon. No supports are needed, but turn on bridging in the slicer:
- Print the body and top piece with the outer face down. The inner web bridges over the grommet pocket.
- The top piece's screw counterbores print as short sideways overhangs.
- Print the spacer with the board side down.

**Checked against** Hammond's 1455D801 STEP and the KiCad board (`../cb750_brain.kicad_pcb`), with the board in the lowest slot and pushed against the cap:
- no overlaps between the body, the top piece, the spacer, the tube and the board;
- spacer 0.05 mm above the board;
- only the tie slots under the spacer and lips.

The PCB has only 3 component 3D models, so component clearance was checked from footprint pads.

Hammond's model is not in this repo (see `../datasheets.md`). To regenerate the parts: `pip install cadquery`, then `python endcap_j1.py`.
