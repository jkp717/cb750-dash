# Brain enclosure end caps

3D-printed end caps for the Hammond 1455D801 tube. Each one replaces Hammond's bezel and end plate.

| File | What |
|---|---|
| `endcap_j1.py` | Parametric CadQuery model of the J1-end cap. Run it to regenerate the STEP and STL. |
| `endcap_j1.step`, `endcap_j1.stl` | Generated from `endcap_j1.py`. Print the STL; open the STEP in CAD. |

The J2-end (antenna) cap is not designed yet.

## J1 cap

- The plate has the bezel's outline. A 3 mm skirt fits over the tube end. Two countersunk holes take Hammond's screws into the tube's screw channels.
- A spacer (9 × 3 × 6 mm) reaches into the tube and sits on the top of the board, between J1's two cable-tie slots. It stops 1.2 mm or more short of the pads.
- The wire slot (10 × 5 mm) is level with the spacer's top face. Seal it after assembly with silicone or adhesive-lined heat shrink.
- "J1 TOP" is engraved on the outside, along the top edge.

**Assembly.** The tie slots end up about 2–5 mm inside the tube, so tie the wires before the board goes in:

1. Thread the 14 wires through the cap's slot before crimping the DTM pins.
2. Solder the wires to J1.
3. Hold the cap against the board end, spacer on the board, with the wires lying on the spacer.
4. Pass a 2.5 mm cable tie down through one slot, under the board, and up through the other. Pull it tight over the wires.
   - The tie also holds the cap to the board.
   - Put the tie head on top. Under the board there is only 2 mm.
5. Slide the board into the lowest slot from the J1 end until the cap seats on the tube, then fit the screws.

**Printing.** ASA, PC or nylon. Print with the outer face down: no supports are needed.

**Checked against** Hammond's 1455D801 STEP and the KiCad board (`../cb750_brain.kicad_pcb`), with the board in the lowest slot:
- no overlaps between the cap, the tube and the board;
- spacer 0.05 mm above the board;
- only the tie slots under the spacer, with 0.8 mm left on each side for the strap.

The PCB has only 3 component 3D models, so component clearance was checked from footprint pads.

Hammond's model is not in this repo (see `../datasheets.md`). To regenerate the cap: `pip install cadquery`, then `python endcap_j1.py`.
