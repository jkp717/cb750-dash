"""
J2 (antenna) end cap for the brain board in a Hammond 1455D801 tube (replaces Hammond's bezel + end plate).

    python endcap_j2.py   -> endcap_j2_ring.stl/.step, endcap_j2_ring_m5_foot_one_side.stl/.step,
                             endcap_j2_body.stl/.step, endcap_j2_top.stl/.step, endcap_j2_spacer.stl/.step
                             endcap_j2_assembly.step (body, top, spacer and plain ring in place, for viewing)

Same design as endcap_j1.py (read its notes first), and it reuses that file's tube sizes, ring, tube-screw
holes and cap plate outline. Same frame, seen from this end: tube axis = Z, tube end face at Z = 0, outside
towards +Z, X across (+X to the right seen from outside), Y up (component side of the board).

What differs from J1:
- J2 is a 4-wire solder footprint (20 AWG) near the board's side: its centre is 8.85 mm left of the tube's
  centre, seen from outside. Its tie slots are 9 mm apart (J1: 12).
- A smaller grommet: sold as 5/16" (the panel hole size); 3/16" bore, 1/2" OD assumed, same flange and
  groove as J1's grommet. Measure yours and set the GROMMET_* values.
- Centred on J2, the grommet pocket would break into the left tube screw's counterbore, so the grommet sits
  GROMMET_SHIFT to the right of J2's centre. The spacer stays centred between J2's tie slots; its funnel runs
  from the grommet bore at the cap to J2's centre at the far end, and it is widened to the right past the
  tie slots (between the board edge and the cap) to carry the bore's half-pipe.
- One join screw, on the right of the top piece. On the left there is no room for one: its pilot would run
  into the left tube screw's counterbore. The crossbar's left end still sits on its shoulder under a lap flap,
  and the ring's wall holds the top piece in, as on J1.
- The plate is J1's thickness, so the ring is J1's: the plain ring is identical to endcap_j1_ring. The
  one-foot ring has its foot on -X (left, seen from outside this end), the same side of the box as the foot
  on endcap_j1_ring_m5_foot_one_side, so a bracket along that side takes both. That is also the side away from the BLE
  module's antenna (board Y 106..112, X +7 .. +13 here): keep metal away from the right half of this cap.
"""

from pathlib import Path

import cadquery as cq

import endcap_j1 as j1
from endcap_j1 import (box, build_ring, rounded_rect, screw_holes,
                       CAP_W, CAP_H, CAP_R, CAP_Z0, CAP_Z1, PLATE_T, RING_CLEAR, SCREW_X, SCREW_Y, CSK_D, SCREW_HOLE_D,
                       SPACER_BOTTOM, TROUGH_Y, TOP_EDGE_Y, JOIN_SEAT_Y, LAP_Z, LAP_W, LAP_PRELOAD, SPLIT_GAP,
                       BAR_Y0, JOIN_CLEAR_D, JOIN_PILOT_D, JOIN_CBORE_D, JOIN_PILOT_BOTTOM_Y, JOIN_SCREW_LEN,
                       INNER_WEB_T, GROMMET_PANEL_T, GROMMET_FLANGE_T, GROMMET_POCKET_CLEAR,
                       TIE_SLOT_W, TIE_SLOT_LEN, TIE_SLOT_FROM_BOARD_END, LIP_CLEAR, LIP_T, LIP_OUT, FUNNEL_MIN_RIM)

# ---- Board (../cb750_brain.kicad_pcb) ---------------------------------------------------------
# J2: footprint at board (170.3, 128), rotated -90: pads 1..4 at board X 170.3, Y 122/126/130/134 (2.4 mm,
# 4 mm pitch); tie slots at board X 175.8, Y 123.5 and 132.5. Board edge at X 178. With the J2 end towards +Z,
# board Y maps to cap X as X = 119.15 - boardY.
J2_CENTRE_X = 119.15 - 128.0                  # -8.85
TIE_SLOT_PITCH = 9.0
PAD_EDGE_FROM_BOARD_END = 178.0 - 170.3 - 1.2  # 6.5: pad row 7.7 mm in, pads 2.4 mm across

# ---- Grommet -------------------------------------------------------------------------------------
GROMMET_ID = 4.76                             # 3/16": 4 x 20 AWG make a bundle of about 3.6 .. 4.8 mm
GROMMET_OD = 12.7                             # 1/2"
GROMMET_PANEL_HOLE = 8.5                      # 5/16" (7.94) + the allowance J1's hole needed (+0.6)
GROMMET_SHIFT = 2.85                          # grommet centre right of J2's centre
GROMMET_X = J2_CENTRE_X + GROMMET_SHIFT        # -6.0
BACK_HOLE_D = GROMMET_ID + 0.7

# ---- Spacer --------------------------------------------------------------------------------------
SPACER_W = TIE_SLOT_PITCH - TIE_SLOT_W         # 7.6: sides flush with the tie slots' inner edges
SPACER_LEN = 5.5                              # from the tube end face into the tube (pads are closer than on J1)
SPACER_H = 3.5
SPACER_EDGE_R = 0.7
FUNNEL_R_END = 6.0                            # trough radius at the far end (pads span 12 mm)
SPACER_EXT_Z0 = -0.5                          # right-side widening from here (clear of the tie slots) to the cap
SPACER_EXT_WALL = 0.9                         # wall beside the bore's half-pipe there

# ---- Top piece -----------------------------------------------------------------------------------
JOIN_D = 9.65                                 # join screw from the grommet axis: the closest the walls allow
JOIN_SCREW_X = [GROMMET_X + JOIN_D]           # right side only
BAR_LEFT, BAR_RIGHT = 11.0, 13.35             # crossbar reach left and right of the grommet axis

# ---- Derived -------------------------------------------------------------------------------------
GROMMET_Y = TROUGH_Y + GROMMET_ID / 2
POCKET_D = GROMMET_OD + 2 * GROMMET_POCKET_CLEAR
POCKET_T = GROMMET_FLANGE_T + GROMMET_POCKET_CLEAR
TOP_HALF_W = POCKET_D / 2
LIP_Z0 = TIE_SLOT_FROM_BOARD_END + TIE_SLOT_LEN + LIP_CLEAR

assert abs(INNER_WEB_T + POCKET_T + GROMMET_PANEL_T - PLATE_T) < 1e-9   # J1's plate, so J1's ring fits
assert PAD_EDGE_FROM_BOARD_END - SPACER_LEN >= 1.0 - 1e-9
assert LIP_Z0 + LIP_T <= SPACER_LEN - SPACER_EDGE_R + 1e-9
assert SPACER_EXT_Z0 >= -TIE_SLOT_FROM_BOARD_END + 0.2 - 1e-9                 # widening clear of the tie slot
assert GROMMET_Y + POCKET_D / 2 <= TOP_EDGE_Y - 1.0                        # >= 1 mm wall above the pocket
cb_r = CSK_D / 2 + 0.2                                                   # tube screw counterbore radius
# Pocket, and the top piece's lap (to GROMMET_Y), clear of the left tube screw's counterbore.
assert ((GROMMET_X + SCREW_X) ** 2 + (GROMMET_Y - SCREW_Y) ** 2) ** 0.5 - POCKET_D / 2 - cb_r >= 1.0
assert (GROMMET_X - TOP_HALF_W - LAP_W - SPLIT_GAP) - (-SCREW_X + cb_r) >= 0.8
assert GROMMET_X + TOP_HALF_W + LAP_W + 1.0 < SCREW_X - cb_r
for x in JOIN_SCREW_X:
    d = abs(x - GROMMET_X)
    assert d - JOIN_PILOT_D / 2 - TOP_HALF_W - SPLIT_GAP >= 1.5
    assert d - JOIN_PILOT_D / 2 - TOP_HALF_W - LAP_W - SPLIT_GAP >= 0.8 - 1e-9
    assert BAR_RIGHT - d - JOIN_CBORE_D / 2 >= 1.0 - 1e-9
    assert abs(abs(x) - SCREW_X) > cb_r + JOIN_PILOT_D / 2 + 1.0
assert GROMMET_X - BAR_LEFT - LAP_W - SPLIT_GAP >= -CAP_W / 2 + 2.0          # body wall left of the crossbar's lap


def funnel_spacer():
    """Spacer centred between J2's tie slots; its top is a funnel from the grommet bore (at the cap's inner
    face) to J2's centre at the far end."""
    L, cx, r0 = SPACER_LEN + CAP_Z0, J2_CENTRE_X, GROMMET_ID / 2     # built from Z = 0, moved up at the end
    f = lambda z: -z / L                                              # 0 at the cap, 1 at the far end
    r_at = lambda z: r0 + (FUNNEL_R_END - r0) * f(z)
    x_at = lambda z: GROMMET_X + (J2_CENTRE_X - GROMMET_X) * f(z)
    half_w = SPACER_W / 2 - FUNNEL_MIN_RIM
    r = FUNNEL_R_END
    top = TROUGH_Y + (r if r <= half_w else r - (r * r - half_w * half_w) ** 0.5)

    outer = box(cx - SPACER_W / 2, cx + SPACER_W / 2, SPACER_BOTTOM, top, -L, 0)
    # Widening on the right, between the board edge and the cap, beside the bore's half-pipe.
    ext_x1 = GROMMET_X + r0 + SPACER_EXT_WALL
    ext = box(cx + SPACER_W / 2 - 0.5, ext_x1, SPACER_BOTTOM, top, SPACER_EXT_Z0 - CAP_Z0, 0)
    sp = outer.union(ext)
    e = 0.3
    circ = lambda z: cq.Wire.makeCircle(r_at(z), cq.Vector(x_at(z), TROUGH_Y + r_at(z), z), cq.Vector(0, 0, 1))
    trough = cq.Solid.makeLoft([circ(e), circ(-L - e)], True)
    sp = sp.cut(cq.Workplane().add(trough))
    R = SPACER_EDGE_R
    rb = box(cx - SPACER_W / 2 - 1, cx + SPACER_W / 2 + 1, TROUGH_Y - R, top + 1, -L - 0.1, -L + R)
    cyl = cq.Workplane("YZ").workplane(offset=cx - SPACER_W / 2 - 1).center(TROUGH_Y - R, -L + R) \
        .circle(R).extrude(SPACER_W + 2)
    sp = sp.cut(rb.cut(cyl)).translate((0, 0, CAP_Z0))
    return sp, top


def build_spacer():
    body, lip_top = funnel_spacer()
    for side in (-1, 1):
        lip = (
            cq.Workplane("XY")
            .workplane(offset=-LIP_Z0)
            .center(J2_CENTRE_X + side * (SPACER_W / 2 + LIP_OUT / 2 - 0.25), (SPACER_BOTTOM + lip_top) / 2)
            .rect(LIP_OUT + 0.5, lip_top - SPACER_BOTTOM)
            .extrude(-LIP_T)
            .edges("|Z").fillet(0.3)
        )
        body = body.union(lip)
    return body


def build_whole():
    body = (cq.Workplane("XY").workplane(offset=CAP_Z0).placeSketch(rounded_rect(CAP_W, CAP_H, CAP_R)).extrude(PLATE_T))
    body = body.cut(screw_holes())
    wp = cq.Workplane("XY").center(GROMMET_X, GROMMET_Y)
    bore = wp.workplane(offset=CAP_Z0 - 0.01).circle(BACK_HOLE_D / 2).extrude(INNER_WEB_T + 0.02)
    pocket = wp.workplane(offset=CAP_Z0 + INNER_WEB_T).circle(POCKET_D / 2).extrude(POCKET_T)
    panel = wp.workplane(offset=CAP_Z1 - GROMMET_PANEL_T - 0.01).circle(GROMMET_PANEL_HOLE / 2).extrude(GROMMET_PANEL_T + 0.02)
    body = body.cut(bore).cut(pocket).cut(panel)
    return body.faces(">Z").edges(cq.selectors.BoxSelector(
        (GROMMET_X - 5.5, GROMMET_Y - 5.5, CAP_Z1 - 0.1),
        (GROMMET_X + 5.5, GROMMET_Y + 5.5, CAP_Z1 + 0.1))).chamfer(0.3)


def top_region(gx=0.0, gy=None):
    gy = gx if gy is None else gy
    cx, w = GROMMET_X, TOP_HALF_W + gx
    slot = box(cx - w, cx + w, GROMMET_Y - gy, 60, -60, 60)
    bar = box(cx - BAR_LEFT - gx, cx + BAR_RIGHT + gx, BAR_Y0 - gy, 60, -60, 60)
    return slot.union(bar)


def build():
    """Returns (body, top, spacer, ring), in place."""
    whole = build_whole()
    g = SPLIT_GAP
    zl = LAP_Z + LAP_PRELOAD
    flap = whole.intersect(top_region(LAP_W, 0).cut(top_region()).intersect(box(-60, 60, -60, 60, -60, zl)))
    ledge_cut = top_region(LAP_W + g, g).intersect(box(-60, 60, -60, 60, -60, zl))
    top = whole.intersect(top_region()).union(flap)
    body = whole.cut(top_region(g)).cut(ledge_cut)
    z = LAP_Z
    for x in JOIN_SCREW_X:
        clear = cq.Solid.makeCylinder(JOIN_CLEAR_D / 2, 20, cq.Vector(x, BAR_Y0 - 0.01, z), cq.Vector(0, 1, 0))
        cbore = cq.Solid.makeCylinder(JOIN_CBORE_D / 2, 20, cq.Vector(x, JOIN_SEAT_Y, z), cq.Vector(0, 1, 0))
        pilot = cq.Solid.makeCylinder(JOIN_PILOT_D / 2, BAR_Y0 - JOIN_PILOT_BOTTOM_Y,
                                      cq.Vector(x, JOIN_PILOT_BOTTOM_Y, z), cq.Vector(0, 1, 0))
        top = top.cut(cq.Workplane().add(cbore)).cut(cq.Workplane().add(clear))
        body = body.cut(cq.Workplane().add(pilot))
    return body, top, build_spacer(), build_ring()


def export(here, name, part):
    cq.exporters.export(part, str(here / f"{name}.step"))
    cq.exporters.export(part, str(here / f"{name}.stl"), tolerance=0.02, angularTolerance=0.1)
    bb = part.val().BoundingBox()
    print(f"{name}: {bb.xlen:.2f} x {bb.ylen:.2f} x {bb.zlen:.2f} mm, x {bb.xmin:.2f} .. {bb.xmax:.2f}, "
          f"volume {part.val().Volume():.0f} mm^3, solids {len(part.solids().vals())}")


if __name__ == "__main__":
    here = Path(__file__).resolve().parent
    body, top, spacer, ring = build()
    for name, part in (("endcap_j2_body", body), ("endcap_j2_top", top), ("endcap_j2_spacer", spacer),
                       ("endcap_j2_ring", ring), ("endcap_j2_ring_m5_foot_one_side", build_ring(feet=(-1,)))):
        export(here, name, part)
    cq.exporters.export(cq.Workplane().add(cq.Compound.makeCompound([body.val(), top.val(), spacer.val(), ring.val()])),
                        str(here / "endcap_j2_assembly.step"))
    print(f"grommet at X {GROMMET_X:+.2f}, Y {GROMMET_Y:+.2f}; J2 centre X {J2_CENTRE_X:+.2f}")
    print(f"spacer {SPACER_W:.1f} wide x {SPACER_H:.1f} high x {SPACER_LEN:.1f} long; join screw at X {JOIN_SCREW_X[0]:+.2f}")
