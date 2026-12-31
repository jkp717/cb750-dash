"""
J1 end cap for the brain board in a Hammond 1455D801 tube (replaces Hammond's bezel + end plate).

    python endcap_j1.py            -> endcap_j1.step, endcap_j1.stl next to this file

Needs CadQuery (pip install cadquery). All sizes in mm.

Frame (same as Hammond's STEP model): tube axis = Z, the tube end face at Z = 0, outside towards +Z.
X = across the tube, Y = up (component side of the board). Seen from outside the cap, +X is to the right.
The board sits in the tube's lowest slot, component side up, J1 end towards this cap.

What it does:
- Plate with the bezel's outline and two countersunk screw holes into the tube's screw channels.
- Skirt over the outside of the tube end (like Hammond's bezel) to locate it.
- Spacer that reaches into the tube and rests on the top of the PCB between J1's two cable-tie slots,
  stopping short of the solder pads. The J1 wires lie on its top face; the cable tie goes through the two
  slots and round the wires, the spacer and the board, which also ties the cap to the board.
- Wire hole (slot) level with the spacer's top face. Seal it with silicone or adhesive heat shrink.

Tube and screw sizes were measured from Hammond's 1455D801 STEP model (not included: Hammond's file stays
local, see ../datasheets.md). Board sizes are from ../cb750_brain.kicad_pcb.
"""

from pathlib import Path

import cadquery as cq

# ---- Hammond 1455D801 tube (measured from Hammond's model) --------------------------------------
TUBE_W, TUBE_H, TUBE_R = 42.5, 23.0, 4.0      # outside profile: rounded rectangle
BEZEL_W, BEZEL_H, BEZEL_R = 44.6, 25.1, 5.05  # Hammond bezel outside; the cap keeps this outline
INNER_HALF_W = 17.75                          # inside walls at X = +/-17.75 (above the board)
FLOOR_Y = -10.0                               # inside floor
SLOT_BOTTOM_Y = -7.97                         # lowest card slot: Y -7.97 .. -6.17, out to X +/-19.75
SCREW_X, SCREW_Y = 17.8, 0.0                  # screw channels
SCREW_D, SCREW_HEAD_D = 3.5, 5.45             # Hammond screw: 3.5 shank, countersunk head ~5.5

# ---- Board (../cb750_brain.kicad_pcb) ---------------------------------------------------------
PCB_T = 1.6
PCB_TOP_Y = SLOT_BOTTOM_Y + PCB_T             # -6.37: board resting on the slot bottom
BOARD_END_GAP = 1.0                           # 78 mm board in an 80 mm tube, centred: 1 mm to each end face
# J1 (footprint at board (108.2, 120), board 100..178 x 100..138.3). Board Y maps to cap X as
# X = boardY - 119.15 with the J1 end towards +Z (component side up).
J1_CENTRE_X = 120.0 - 119.15                  # +0.85: J1 and its tie slots are centred on board Y = 120
TIE_SLOT_PITCH = 12.0                         # slots at board Y 114 and 126 (1.4 mm wide, 3 mm long)
TIE_SLOT_W = 1.4
PAD_EDGE_FROM_BOARD_END = 7.2                 # first pad row at 8.2 mm, pads 2.0 mm across

# ---- Cap design parameters ---------------------------------------------------------------------
PLATE_T = 3.0                                 # outside the tube end face: Z 0 .. 3 (same as Hammond's)
SKIRT_DEPTH = 3.0                             # over the tube outside: Z -3 .. 0 (same as Hammond's bezel)
SKIRT_CLEAR = 0.15                            # per side, skirt to tube
SCREW_HOLE_D = 3.8                            # clearance for the 3.5 mm screw
CSK_D = 5.9                                   # countersink at the outer face (head 5.45)

SPACER_CLEAR_EACH_SIDE = 0.8                  # room for the tie strap rising out of each slot
SPACER_W = TIE_SLOT_PITCH - TIE_SLOT_W - 2 * SPACER_CLEAR_EACH_SIDE   # 9.0
SPACER_LEN = 6.0                              # from the tube end face into the tube (see note below)
SPACER_H = 3.0                                # above the board; the wires lie on top
SPACER_SEAT_GAP = 0.05                        # spacer bottom just above the board top
SPACER_EDGE_R = 1.2                           # rounded inner top edge where the wires bend down to the pads

WIRE_SLOT_W = 10.0                            # wire hole: obround, bottom level with the spacer top
WIRE_SLOT_H = 5.0
WIRE_SLOT_CHAMFER = 0.6

# Spacer length check: board centred -> it ends 6 - 1 = 5 mm in from the board edge, 2.2 mm short of the
# pads. Board pushed 1 mm towards this cap -> 1.2 mm short of the pads. Board pushed 1 mm away -> it still
# covers the tie slots (board 0.7 .. 3.7 mm from its edge).
assert PAD_EDGE_FROM_BOARD_END - SPACER_LEN >= 1.0          # board against the cap: >= 1 mm to the pads
assert SPACER_LEN - 2 * BOARD_END_GAP >= 3.7                # board 2 mm away: still over the tie slots


def rounded_rect(w, h, r):
    return cq.Sketch().rect(w, h).vertices().fillet(r)


def build():
    # Plate (Z 0 .. PLATE_T) and skirt (Z -SKIRT_DEPTH .. 0), one outline.
    body = (
        cq.Workplane("XY")
        .workplane(offset=-SKIRT_DEPTH)
        .placeSketch(rounded_rect(BEZEL_W, BEZEL_H, BEZEL_R))
        .extrude(SKIRT_DEPTH + PLATE_T)
    )
    pocket = (
        cq.Workplane("XY")
        .workplane(offset=-SKIRT_DEPTH)
        .placeSketch(rounded_rect(TUBE_W + 2 * SKIRT_CLEAR, TUBE_H + 2 * SKIRT_CLEAR, TUBE_R + SKIRT_CLEAR))
        .extrude(SKIRT_DEPTH)
    )
    body = body.cut(pocket)

    # Countersunk screw holes from the outer face.
    body = (
        body.faces(">Z").workplane(centerOption="ProjectedOrigin")
        .pushPoints([(-SCREW_X, SCREW_Y), (SCREW_X, SCREW_Y)])
        .cskHole(SCREW_HOLE_D, CSK_D, 90)
    )

    # Spacer: from the tube end face (Z = 0) into the tube (towards -Z), resting on the board.
    spacer_bottom = PCB_TOP_Y + SPACER_SEAT_GAP
    spacer = (
        cq.Workplane("XY")
        .center(J1_CENTRE_X, spacer_bottom + SPACER_H / 2)
        .rect(SPACER_W, SPACER_H)
        .extrude(-SPACER_LEN)
        .edges("<Z and >Y").fillet(SPACER_EDGE_R)
        .edges("|Z and >Y").fillet(0.5)
    )
    body = body.union(spacer)

    # Wire hole through the plate, bottom level with the spacer top.
    slot_cy = spacer_bottom + SPACER_H + WIRE_SLOT_H / 2
    hole = (
        cq.Workplane("XY")
        .workplane(offset=-0.01)
        .center(J1_CENTRE_X, slot_cy)
        .slot2D(WIRE_SLOT_W, WIRE_SLOT_H)
        .extrude(PLATE_T + 0.02)
    )
    body = body.cut(hole)
    body = body.faces(">Z").edges(cq.selectors.BoxSelector(
        (J1_CENTRE_X - WIRE_SLOT_W, slot_cy - WIRE_SLOT_H, PLATE_T - 0.1),
        (J1_CENTRE_X + WIRE_SLOT_W, slot_cy + WIRE_SLOT_H, PLATE_T + 0.1))).chamfer(WIRE_SLOT_CHAMFER)

    # Marking on the outer face, top edge: which end and which way up.
    label = cq.Workplane("XY").workplane(offset=PLATE_T).center(0, 7.5).text("J1  TOP", 3.5, -0.4, kind="bold")
    body = body.cut(label)
    return body


if __name__ == "__main__":
    here = Path(__file__).resolve().parent
    cap = build()
    cq.exporters.export(cap, str(here / "endcap_j1.step"))
    cq.exporters.export(cap, str(here / "endcap_j1.stl"), tolerance=0.02, angularTolerance=0.1)
    bb = cap.val().BoundingBox()
    print(f"endcap_j1: {bb.xlen:.2f} x {bb.ylen:.2f} x {bb.zlen:.2f} mm, volume {cap.val().Volume():.0f} mm^3")
    print(f"spacer {SPACER_W:.1f} wide x {SPACER_H:.1f} high x {SPACER_LEN:.1f} long, centre X {J1_CENTRE_X:+.2f}")
