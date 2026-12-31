# Brain enclosure end caps

3D-printed end caps for the Hammond 1455D801 tube. Each one replaces Hammond's bezel and end plate.

| File | What |
|---|---|
| `endcap_j1.py` | Parametric CadQuery model of the J1-end cap. Run it to regenerate the files below. |
| `endcap_j1_top.stl`, `.step` | Top half: print this. |
| `endcap_j1_bottom.stl`, `.step` | Bottom half: print this. |
| `endcap_j1_spacer.stl`, `.step` | Wire spacer, tied to the board: print this. |
| `endcap_j1_assembly.step` | All three parts in place, for viewing in CAD. |

The J2-end (antenna) cap is not designed yet.

## J1 cap

**Cap** (two halves):
- The plate has the bezel's outline. A 3 mm skirt fits over the tube end. Two countersunk holes take Hammond's screws into the tube's screw channels.
- **Split:** horizontal, through the axis of the two tube screws, so the cap comes off the wires without de-pinning the plug.
  - Each countersink is half in each half, so the two tube screws hold both halves, and as they tighten their cones pull the joint shut. No other screws.
  - Once the cap is on the tube, the skirt stops the halves moving apart.
  - Don't overtighten: each half has only half a countersink.
- **Tongue and groove:** a tongue on the top half runs along the joint into a groove in the bottom half, either side of the grommet and between the screw holes. It stops 1.5 mm inside the side faces, so the ends are closed.
  - The tongue is 1.6 mm wide, centred in the plate's thickness, and sticks out 1.0 mm. The groove has 0.25 mm clearance on each face; adjust `TONGUE_CLEAR` for your printer.
- **Grommet seat:** for a standard rubber grommet: 5/16" ID × 5/8" OD, for a 7/16" hole in a 1/16" panel (e.g. Lawson 3430). It is centred on the split, so each half holds half of it.
  - The grommet's inner flange won't fit above the spacer, so it sits in a pocket inside a thicker plate (6.7 mm). From the outside in: a 1/16" outer web with an 11.7 mm hole (7/16" plus 0.6 mm; 11.2 mm printed tight), the pocket, then a 1.6 mm inner web with a hole the size of the grommet's bore.
  - The screw holes are counterbored, so the tube screws still reach as far into the tube.

**Spacer** (a separate part, not joined to the cap):
- 10.6 × 2.35 × 6 mm. It sits on the top of the board inside the tube, against the cap's inner face, and the cable tie holds it to the board. Because it isn't part of the cap, the cap comes off without cutting the tie.
  - It spans the full width between J1's two cable-tie slots, with its sides flush with the slots' inner edges, so each strap rises straight up against it.
  - It stops 1.2 mm short of the pads.
- **Funnel:** the spacer's top guides the wires into the grommet while supporting them.
  - At the plate it is a half-pipe with the grommet bore's radius and axis.
  - Towards the pads it opens out to a shallow trough (radius 8 mm).
  - The trough bottom stays level with the bore bottom all the way, and the far end is rounded where the wires bend down to the pads.
  - The side walls have one flat top, level with the top at the far end, where the funnel is widest and leaves a 0.9 mm rim. That puts the wall tops 1.3 mm above the trough bottom.
- **Lips:** one on each side of the spacer (0.9 mm thick, sticking out 1.2 mm), just past the far end of the tie slot. They stop the strap sliding towards the pads. The cap's inner face closes the near end, so each strap runs in a 3.2 mm channel (for a 2.5 mm tie).

**Taking the cap off without de-pinning the plug:** remove the two tube screws and slide the cap off the tube end. The halves come apart and the grommet comes away on the wires; it doesn't need slitting. The spacer and cable tie stay on the board.

**Assembly.** The tie slots end up about 1–4 mm inside the tube, so tie the wires before the board goes in:
1. Solder the wires to J1, and put the grommet on the bundle.
2. Put the spacer on the board between the tie slots, with its near end flush with the board's edge and the lips towards the pads. Lay the wires in its funnel.
3. Pass a 2.5 mm cable tie down through one slot, under the board, and up through the other. Pull it tight over the wires, between the lips and the board's edge. The tie holds the spacer down.
   - Put the tie head on top. Under the board there is only 2 mm.
4. Slide the board into the lowest slot from the J1 end.
5. Close the two halves round the grommet, push the cap onto the tube end, and fit the tube screws. The cap's inner face should meet the board's edge and the spacer's near end.

Things to check:
- **Grommet flange thickness:** 3.2 mm is assumed. Measure your grommet and set `GROMMET_FLANGE_T` and the other `GROMMET_*` values.
- **Seal:** 14 × 22 AWG make a bundle of about 5.5–7 mm, loose in the 7.9 mm bore. A grommet on loose wires keeps out splash and dirt, but water can wick between the wires. For a better seal, put a sleeve of heat shrink over the bundle where it passes through, to bring it up to about 8 mm.

**Printing.** ASA, PC or nylon. No supports are needed, but turn on bridging in the slicer:
- Print both halves with the outer face down. The inner web bridges over the grommet pocket.
- The tongue prints as a short sideways overhang (1 mm).
- Print the spacer with the board side down.

**Checked against** Hammond's 1455D801 STEP and the KiCad board (`../cb750_brain.kicad_pcb`), with the board in the lowest slot and pushed against the cap:
- no overlaps between the two halves, the spacer, the tube and the board;
- spacer 0.05 mm above the board;
- only the tie slots under the spacer and lips.

The PCB has only 3 component 3D models, so component clearance was checked from footprint pads.

Hammond's model is not in this repo (see `../datasheets.md`). To regenerate the parts: `pip install cadquery`, then `python endcap_j1.py`.
