"""
J1 end cap for the brain board in a Hammond 1455D801 tube (replaces Hammond's bezel + end plate).

    python endcap_j1.py   -> endcap_j1.step/.stl (plain wire slot, sealed with sealant)
                             endcap_j1_grommet.step/.stl (rubber grommet)

Needs CadQuery (pip install cadquery). All sizes in mm.

Frame (same as Hammond's STEP model): tube axis = Z, the tube end face at Z = 0, outside towards +Z.
X = across the tube, Y = up (component side of the board). Seen from outside the cap, +X is to the right.
The board sits in the tube's lowest slot, component side up, J1 end towards this cap.

What it does:
- Plate with the bezel's outline and two countersunk screw holes into the tube's screw channels.
- Skirt over the outside of the tube end (like Hammond's bezel) to locate it.
- Spacer that reaches into the tube and rests on the top of the PCB, spanning the full width between J1's
  two cable-tie slots (its sides line up with the slots' inner edges), stopping short of the solder pads.
  A lip on each side, just past the far end of the tie slot, keeps the strap in place; the plate's inner
  face closes the near end, so each strap runs in a channel. The lips assume the board is pushed against
  the cap's inner face when it is tied. The J1 wires lie on its top face; the cable tie goes through the two
  slots and round the wires, the spacer and the board, which also ties the cap to the board.
- Wire exit, one of two variants:
  slot     obround slot level with the spacer's top face; seal it with silicone or adhesive heat shrink.
  grommet  hole for a standard rubber grommet (5/16" ID, 5/8" OD, 7/16" panel hole, 1/16" panel). The
           grommet's inner flange is too big for the space above the spacer, so the plate is thicker and
           the inner flange sits in a pocket inside it: outer web 1/16" thick with the 7/16" hole, the
           pocket, then an inner web with a hole the size of the grommet's bore, level with the spacer top.
           The screw holes are counterbored so the screws still reach as far into the tube.
- "Inputs" engraved on the outer face.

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
TIE_SLOT_LEN = 3.0
TIE_SLOT_FROM_BOARD_END = 0.7                 # slot runs 0.7 .. 3.7 mm in from the board edge
PAD_EDGE_FROM_BOARD_END = 7.2                 # first pad row at 8.2 mm, pads 2.0 mm across

# ---- Cap design parameters ---------------------------------------------------------------------
PLATE_T = 3.0                                 # outside the tube end face: Z 0 .. 3 (same as Hammond's)
SKIRT_DEPTH = 3.0                             # over the tube outside: Z -3 .. 0 (same as Hammond's bezel)
SKIRT_CLEAR = 0.15                            # per side, skirt to tube
SCREW_HOLE_D = 3.8                            # clearance for the 3.5 mm screw
CSK_D = 5.9                                   # countersink at the outer face (head 5.45)

SPACER_W = TIE_SLOT_PITCH - TIE_SLOT_W         # 10.6: sides flush with the tie slots' inner edges
SPACER_LEN = 6.0                              # from the tube end face into the tube (see note below)
SPACER_H = 3.0                                # above the board; the wires lie on top
SPACER_SEAT_GAP = 0.05                        # spacer bottom just above the board top
SPACER_EDGE_R = 1.2                           # rounded inner top edge where the wires bend down to the pads
LIP_CLEAR = 0.2                               # strap channel: slot length + this at the far end
LIP_T = 0.9                                   # lip thickness along the tube
LIP_OUT = 1.2                                 # lip sticks out this far from the spacer side (slot is 1.4 wide)

WIRE_SLOT_W = 10.0                            # wire hole: obround, bottom level with the spacer top
WIRE_SLOT_H = 5.0
WIRE_SLOT_CHAMFER = 0.6

# Grommet: common 5/16" ID x 5/8" OD for a 7/16" hole in 1/16" panel (e.g. Lawson 3430, Heyco and Essentra
# equivalents). Measure yours, especially the flange thickness, and adjust.
GROMMET_ID = 7.94                             # 5/16": takes 14 x 22 AWG (bundle about 5.5 .. 7 mm)
GROMMET_OD = 15.9                             # 5/8"
GROMMET_PANEL_HOLE = 11.2                     # 7/16" (11.11) + print allowance
GROMMET_PANEL_T = 1.6                         # 1/16"
GROMMET_FLANGE_T = 3.2                        # each flange (assumed; overall height about 8 mm)
GROMMET_POCKET_CLEAR = 0.3                    # pocket over the inner flange: radial and axial
INNER_WEB_T = 1.6                             # carries the spacer
LABEL = "Inputs"

# Grommet variant: the spacer top is a funnel. At the plate it is a half-pipe matching the grommet bore
# (same radius and axis); towards the pads it opens out to nearly the spacer width with a flatter curve.
# The trough bottom stays level with the bore bottom all the way, so the wires are supported throughout.
FUNNEL_R_END = 8.0                            # trough radius at the spacer's far end
FUNNEL_MIN_RIM = 0.9                          # the walls' top is lowered along the funnel to keep this rim

# Board pushed against the cap's inner face (as tied): spacer ends 1.2 mm short of the pads, lips clear too.
LIP_Z0 = TIE_SLOT_FROM_BOARD_END + TIE_SLOT_LEN + LIP_CLEAR  # 3.9: lip inner face, from the cap's inner face
assert PAD_EDGE_FROM_BOARD_END - SPACER_LEN >= 1.0
assert LIP_Z0 + LIP_T <= SPACER_LEN - SPACER_EDGE_R + 1e-9


def rounded_rect(w, h, r):
    return cq.Sketch().rect(w, h).vertices().fillet(r)


def screw_holes(plate_t):
    """Through holes with the countersink seated 3 mm above the tube end, counterbored above that."""
    cut = None
    for x in (-SCREW_X, SCREW_X):
        c = cq.Workplane("XY").workplane(offset=-0.01).center(x, SCREW_Y).circle(SCREW_HOLE_D / 2).extrude(plate_t + 0.02)
        h = (CSK_D - SCREW_HOLE_D) / 2                           # 90 degree countersink depth
        cone = cq.Solid.makeCone(SCREW_HOLE_D / 2, CSK_D / 2, h, cq.Vector(x, SCREW_Y, PLATE_T - h))
        c = c.union(cq.Workplane().add(cone))
        if plate_t > PLATE_T:
            c = c.union(cq.Workplane("XY").workplane(offset=PLATE_T).center(x, SCREW_Y)
                        .circle(CSK_D / 2 + 0.2).extrude(plate_t - PLATE_T + 0.01))
        cut = c if cut is None else cut.union(c)
    return cut


def funnel_spacer(bottom, trough_y, axis_y):
    """Spacer whose top is a funnel from the grommet bore (at Z = 0) out to the far end (Z = -SPACER_LEN).
    Returns the solid and the wall-top height at the lips."""
    L, cx, r0 = SPACER_LEN, J1_CENTRE_X, GROMMET_ID / 2
    r_at = lambda z: r0 + (FUNNEL_R_END - r0) * (-z / L)       # trough radius, linear along the spacer
    half_w = SPACER_W / 2 - FUNNEL_MIN_RIM

    def wall_top(z):                                            # highest wall that still leaves the rim
        r = r_at(z)
        return trough_y + (r if r <= half_w else r - (r * r - half_w * half_w) ** 0.5)

    def rect_wire(z):
        top = wall_top(z)
        return cq.Wire.makePolygon([cq.Vector(cx - SPACER_W / 2, bottom, z), cq.Vector(cx + SPACER_W / 2, bottom, z),
                                    cq.Vector(cx + SPACER_W / 2, top, z), cq.Vector(cx - SPACER_W / 2, top, z)], close=True)
    zs = [-L * i / 12 for i in range(13)]
    outer = cq.Solid.makeLoft([rect_wire(z) for z in zs], True)
    # Trough: loft between the bore circle and the wider end circle, bottoms on one level.
    e = 0.3                                                     # run past both ends; keep the taper exact
    circ = lambda z: cq.Wire.makeCircle(r_at(z), cq.Vector(cx, trough_y + r_at(z), z), cq.Vector(0, 0, 1))
    trough = cq.Solid.makeLoft([circ(e), circ(-L - e)], True)
    sp = cq.Workplane().add(outer).cut(cq.Workplane().add(trough))
    # Round over the far end where the wires bend down to the pads: remove what lies outside a cylinder
    # (axis across the tube) tangent to the trough bottom and the end face.
    R = SPACER_EDGE_R
    box = cq.Workplane("XY").box(SPACER_W + 1, axis_y - trough_y + R + 1, R + 0.1, centered=(True, False, False)) \
        .translate((cx, trough_y - R, -L - 0.1))
    cyl = cq.Workplane("YZ").workplane(offset=cx - SPACER_W / 2 - 1).center(trough_y - R, -L + R) \
        .circle(R).extrude(SPACER_W + 2)
    sp = sp.cut(box.cut(cyl))
    return sp, wall_top(-(LIP_Z0 + LIP_T))


def build(variant="slot"):
    spacer_bottom = PCB_TOP_Y + SPACER_SEAT_GAP
    spacer_top = spacer_bottom + SPACER_H
    pocket_d = GROMMET_OD + 2 * GROMMET_POCKET_CLEAR
    pocket_t = GROMMET_FLANGE_T + GROMMET_POCKET_CLEAR
    plate_t = PLATE_T if variant == "slot" else INNER_WEB_T + pocket_t + GROMMET_PANEL_T
    grommet_y = spacer_top + GROMMET_ID / 2                      # bore bottom level with the spacer top
    if variant == "grommet":
        assert grommet_y + pocket_d / 2 <= BEZEL_H / 2 - 1.0     # >= 1 mm wall above the pocket
        assert J1_CENTRE_X + pocket_d / 2 < SCREW_X - CSK_D / 2 - 1.0

    # Plate (Z 0 .. plate_t) and skirt (Z -SKIRT_DEPTH .. 0), one outline.
    body = (
        cq.Workplane("XY")
        .workplane(offset=-SKIRT_DEPTH)
        .placeSketch(rounded_rect(BEZEL_W, BEZEL_H, BEZEL_R))
        .extrude(SKIRT_DEPTH + plate_t)
    )
    skirt_pocket = (
        cq.Workplane("XY")
        .workplane(offset=-SKIRT_DEPTH)
        .placeSketch(rounded_rect(TUBE_W + 2 * SKIRT_CLEAR, TUBE_H + 2 * SKIRT_CLEAR, TUBE_R + SKIRT_CLEAR))
        .extrude(SKIRT_DEPTH)
    )
    body = body.cut(skirt_pocket).cut(screw_holes(plate_t))

    # Spacer: from the tube end face (Z = 0) into the tube (towards -Z), resting on the board.
    if variant == "grommet":
        spacer, lip_top = funnel_spacer(spacer_bottom, spacer_top, grommet_y)
    else:
        lip_top = spacer_top
        spacer = (
        cq.Workplane("XY")
        .center(J1_CENTRE_X, spacer_bottom + SPACER_H / 2)
        .rect(SPACER_W, SPACER_H)
        .extrude(-SPACER_LEN)
        .edges("<Z and >Y").fillet(SPACER_EDGE_R)
        .edges("|Z and >Y").fillet(0.5)
        )
    body = body.union(spacer)
    for side in (-1, 1):
        lip = (
            cq.Workplane("XY")
            .workplane(offset=-LIP_Z0)
            .center(J1_CENTRE_X + side * (SPACER_W / 2 + LIP_OUT / 2 - 0.25), (spacer_bottom + lip_top) / 2)
            .rect(LIP_OUT + 0.5, lip_top - spacer_bottom)        # 0.5 overlap into the spacer
            .extrude(-LIP_T)
            .edges("|Z").fillet(0.3)
        )
        body = body.union(lip)

    if variant == "slot":
        # Wire slot through the plate, bottom level with the spacer top.
        slot_cy = spacer_top + WIRE_SLOT_H / 2
        hole = (
            cq.Workplane("XY")
            .workplane(offset=-0.01)
            .center(J1_CENTRE_X, slot_cy)
            .slot2D(WIRE_SLOT_W, WIRE_SLOT_H)
            .extrude(plate_t + 0.02)
        )
        body = body.cut(hole)
        body = body.faces(">Z").edges(cq.selectors.BoxSelector(
            (J1_CENTRE_X - WIRE_SLOT_W, slot_cy - WIRE_SLOT_H, plate_t - 0.1),
            (J1_CENTRE_X + WIRE_SLOT_W, slot_cy + WIRE_SLOT_H, plate_t + 0.1))).chamfer(WIRE_SLOT_CHAMFER)
        label_y = 7.5
    else:
        wp = cq.Workplane("XY").center(J1_CENTRE_X, grommet_y)
        bore = wp.workplane(offset=-0.01).circle(GROMMET_ID / 2).extrude(INNER_WEB_T + 0.02)
        pocket = wp.workplane(offset=INNER_WEB_T).circle(pocket_d / 2).extrude(pocket_t)
        panel = wp.workplane(offset=INNER_WEB_T + pocket_t - 0.01).circle(GROMMET_PANEL_HOLE / 2).extrude(GROMMET_PANEL_T + 0.02)
        body = body.cut(bore).cut(pocket).cut(panel)
        body = body.faces(">Z").edges(cq.selectors.BoxSelector(
            (J1_CENTRE_X - 6, grommet_y - 6, plate_t - 0.1),
            (J1_CENTRE_X + 6, grommet_y + 6, plate_t + 0.1))).chamfer(0.3)
        label_y = -10.0                                          # below the grommet's outer flange

    label = cq.Workplane("XY").workplane(offset=plate_t).center(0, label_y).text(LABEL, 3.5, -0.4, kind="bold")
    return body.cut(label)


if __name__ == "__main__":
    here = Path(__file__).resolve().parent
    for variant, name in (("slot", "endcap_j1"), ("grommet", "endcap_j1_grommet")):
        cap = build(variant)
        cq.exporters.export(cap, str(here / f"{name}.step"))
        cq.exporters.export(cap, str(here / f"{name}.stl"), tolerance=0.02, angularTolerance=0.1)
        bb = cap.val().BoundingBox()
        print(f"{name}: {bb.xlen:.2f} x {bb.ylen:.2f} x {bb.zlen:.2f} mm, volume {cap.val().Volume():.0f} mm^3")
    print(f"funnel: bore radius {GROMMET_ID / 2:.2f} at the plate -> {FUNNEL_R_END} at the far end, rim at least {FUNNEL_MIN_RIM} mm")
    print(f"lips: strap channel {LIP_Z0:.1f} mm from the cap's inner face, {LIP_T} thick, stick out {LIP_OUT}")
    print(f"spacer {SPACER_W:.1f} wide x {SPACER_H:.1f} high x {SPACER_LEN:.1f} long, centre X {J1_CENTRE_X:+.2f}")
