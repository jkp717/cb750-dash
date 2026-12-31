# Brain enclosure end caps

3D-printed end caps for the Hammond 1455D801 tube. Each one replaces Hammond's bezel and end plate.

| File | What |
|---|---|
| `endcap_j1.py` | Parametric CadQuery model of the J1-end cap. Run it to regenerate the files below. |
| `endcap_j1_body.stl`, `.step` | C-shaped body: print this. |
| `endcap_j1_top.stl`, `.step` | Removable top piece: print this. |
| `endcap_j1_assembly.step` | Both parts in place, for viewing in CAD. |

The J2-end (antenna) cap is not designed yet.

## J1 cap

**Body** (C-shaped):
- The plate has the bezel's outline. A 3 mm skirt fits over the tube end. Two countersunk holes take Hammond's screws into the tube's screw channels.
- **Grommet seat:** the lower half of the seat for a standard rubber grommet: 5/16" ID × 5/8" OD, for a 7/16" hole in a 1/16" panel (e.g. Lawson 3430).
  - The grommet's inner flange won't fit above the spacer, so it sits in a pocket inside a thicker plate (6.7 mm). From the outside in: a 1/16" outer web with the 7/16" hole, the pocket, then a 1.6 mm inner web with a hole the size of the grommet's bore.
  - The screw holes are counterbored, so the tube screws still reach as far into the tube.
- **Spacer:** 10.6 × 3 × 6 mm. It reaches into the tube and sits on the top of the board.
  - It spans the full width between J1's two cable-tie slots, with its sides flush with the slots' inner edges, so each strap rises straight up against it.
  - It stops 1.2 mm short of the pads.
- **Funnel:** the spacer's top guides the wires into the grommet while supporting them.
  - At the plate it is a half-pipe with the grommet bore's radius and axis.
  - Towards the pads it opens out to a shallow trough (radius 8 mm).
  - The trough bottom stays level with the bore bottom all the way, and the far end is rounded where the wires bend down to the pads.
  - The walls drop along the funnel to keep a rim of at least 0.9 mm.
- **Lips:** one on each side of the spacer (0.9 mm thick, sticking out 1.2 mm), just past the far end of the tie slot. They stop the strap sliding towards the pads. The plate's inner face closes the near end, so each strap runs in a 3.2 mm channel (for a 2.5 mm tie).
- **Label:** "Inputs" is engraved below the grommet.

**Top piece:**
- Everything above the grommet's centre line, as wide as the grommet pocket (16.5 mm), including the top strip of the skirt. It holds the upper half of the grommet.
- It's a T: a crossbar along the top edge sits on shoulders of the body.
- **Screws:** two M2.6 × 10 pan-head screws go down through the ends of the crossbar and thread straight into 2.2 mm pilot holes in the body. No inserts.
  - The pilot holes run down the middle of the plate's thickness and take screws up to 12 mm long.
  - The heads sit on the top edge, about 2 mm proud. The plate is too thin to recess them.
  - For M2.3 or M3 screws, change `JOIN_PILOT_D` (about 1.9 mm for M2.3, 2.5 mm for M3) and `JOIN_CLEAR_D`.
- **Tongue and groove:** a tongue on the top piece runs all along the joint, in a groove in the body. It goes up both slot walls, along both shoulders, and up the ends of the crossbar.
  - It helps seal the joint and keeps the faces flush.
  - The tongue is 1.6 mm wide, centred in the plate's thickness, and sticks out 1.0 mm. The groove has 0.15 mm clearance on each face.
  - The tongues all run up and down or point down, so the top piece drops straight in and lifts straight out.
- 0.1 mm clearance to the body on every face.

**Taking the cap off without de-pinning the plug:**
1. Remove the two tube screws and slide the cap off the tube end.
2. Cut the cable tie.
3. Remove the two screws on the top edge and lift off the top piece.
4. Lift the wires, with the grommet still on them, up out of the C. The grommet doesn't need slitting.

**Assembly.** The tie slots end up about 1–4 mm inside the tube, so tie the wires before the board goes in:
1. Solder the wires to J1, and put the grommet on the bundle.
2. Lay the bundle in the body: the grommet in its lower seat, the wires in the funnel.
3. Fit the top piece with its two screws.
4. Hold the cap against the board end, with the board's edge pushed against the cap's inner face and the spacer on the board. The lips are placed for the board in that position.
5. Pass a 2.5 mm cable tie down through one slot, under the board, and up through the other. Pull it tight over the wires.
   - The tie also holds the cap to the board.
   - Put the tie head on top. Under the board there is only 2 mm.
6. Slide the board into the lowest slot from the J1 end until the cap seats on the tube, then fit the tube screws.

Things to check:
- **Grommet flange thickness:** 3.2 mm is assumed. Measure your grommet and set `GROMMET_FLANGE_T` and the other `GROMMET_*` values.
- **Seal:** 14 × 22 AWG make a bundle of about 5.5–7 mm, loose in the 7.9 mm bore. A grommet on loose wires keeps out splash and dirt, but water can wick between the wires. For a better seal, put a sleeve of heat shrink over the bundle where it passes through, to bring it up to about 8 mm.

**Printing.** ASA, PC or nylon. Print both parts with the outer face down. No supports are needed, but turn on bridging in the slicer:
- Both parts: the inner web bridges over the grommet pocket.
- The tongue and groove print as short sideways overhangs (about 1 mm).

**Checked against** Hammond's 1455D801 STEP and the KiCad board (`../cb750_brain.kicad_pcb`), with the board in the lowest slot and pushed against the cap:
- no overlaps between the body, the top piece, the tube and the board;
- spacer 0.05 mm above the board;
- only the tie slots under the spacer and lips.

The PCB has only 3 component 3D models, so component clearance was checked from footprint pads.

Hammond's model is not in this repo (see `../datasheets.md`). To regenerate the parts: `pip install cadquery`, then `python endcap_j1.py`.
