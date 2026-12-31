# Brain enclosure end caps

3D-printed end caps for the Hammond 1455D801 tube. Each one replaces Hammond's bezel and end plate.

| File | What |
|---|---|
| `endcap_j1.py` | Parametric CadQuery model of the J1-end cap, both variants. Run it to regenerate the STEP and STL files. |
| `endcap_j1.step`, `.stl` | Slot variant: a plain wire slot, sealed with sealant. |
| `endcap_j1_grommet.step`, `.stl` | Grommet variant: a standard rubber grommet. |

The J2-end (antenna) cap is not designed yet.

## J1 cap

- The plate has the bezel's outline. A 3 mm skirt fits over the tube end. Two countersunk holes take Hammond's screws into the tube's screw channels.
- A spacer (10.6 × 3 × 6 mm) reaches into the tube and sits on the top of the board. It spans the full width between J1's two cable-tie slots, with its sides flush with the slots' inner edges, so each strap rises straight up against the spacer's side. It stops 1.2 mm short of the pads.
- A lip (0.9 mm thick, sticking out 1.2 mm) on each side of the spacer, just past the far end of the tie slot, stops the strap sliding towards the pads. The plate's inner face closes the near end, so each strap runs in a 3.2 mm channel (for a 2.5 mm tie).
- Wire exit, one of two variants:
  - **Slot:** 10 × 5 mm, level with the spacer's top face. Seal it after assembly with silicone or adhesive-lined heat shrink. Plate 3 mm.
  - **Grommet:** standard rubber grommet, 5/16" ID × 5/8" OD, for a 7/16" hole in a 1/16" panel (e.g. Lawson 3430). The bore's bottom edge is level with the spacer top.
    - The grommet's inner flange won't fit above the spacer, so it sits in a pocket inside a thicker plate (6.5 mm). The plate has an outer web 1/16" thick with the 7/16" hole, the pocket, then a 1.6 mm inner web that carries the spacer.
    - The screw holes are counterbored, so the screws reach into the tube as far as in the slot variant.
    - The spacer's top is a funnel that guides the wires into the grommet while supporting them.
      - At the plate it is a half-pipe with the grommet bore's radius and axis.
      - Towards the pads it opens out to a shallow trough nearly as wide as the spacer (radius 8 mm).
      - The trough bottom stays level with the bore bottom all the way, and the far end is rounded where the wires bend down to the pads.
      - The walls drop along the funnel to keep a rim of at least 0.9 mm. The lips rise to match the walls.
    - Fit the grommet before assembly: push the inner flange through the 7/16" hole from outside until it pops into the pocket.
    - The flange thickness (3.2 mm) is assumed. Measure your grommet and set `GROMMET_FLANGE_T` and the other `GROMMET_*` values.
    - 14 × 22 AWG make a bundle of about 5.5–7 mm, loose in the 7.9 mm bore. A grommet on loose wires keeps out splash and dirt, but water can wick between the wires. For a better seal, put a sleeve of heat shrink over the bundle where it passes through, to bring it up to about 8 mm.
- "Inputs" is engraved on the outside: along the top edge on the slot variant, below the grommet on the grommet variant.

**Assembly.** The tie slots end up about 2–5 mm inside the tube, so tie the wires before the board goes in:

1. Thread the 14 wires through the cap's slot (or the fitted grommet) before crimping the DTM pins.
2. Solder the wires to J1.
3. Hold the cap against the board end, with the board's edge pushed against the cap's inner face, the spacer on the board, and the wires lying on the spacer. The lips are placed for the board in that position.
4. Pass a 2.5 mm cable tie down through one slot, under the board, and up through the other. Pull it tight over the wires.
   - The tie also holds the cap to the board.
   - Put the tie head on top. Under the board there is only 2 mm.
5. Slide the board into the lowest slot from the J1 end until the cap seats on the tube, then fit the screws.

**Printing.** ASA, PC or nylon. Print with the outer face down: no supports are needed. On the grommet variant the inner web bridges over the pocket (about 16 mm); turn on bridging in the slicer.

**Checked against** Hammond's 1455D801 STEP and the KiCad board (`../cb750_brain.kicad_pcb`), with the board in the lowest slot:
- no overlaps between the cap, the tube and the board;
- spacer 0.05 mm above the board;
- only the tie slots under the spacer and lips.

The PCB has only 3 component 3D models, so component clearance was checked from footprint pads.

Hammond's model is not in this repo (see `../datasheets.md`). To regenerate the cap: `pip install cadquery`, then `python endcap_j1.py`.
