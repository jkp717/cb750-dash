"""
J1 end cap for the brain board in a Hammond 1455D801 tube (replaces Hammond's bezel + end plate).

    python endcap_j1.py   -> endcap_j1_ring.stl/.step, endcap_j1_body.stl/.step, endcap_j1_top.stl/.step,
                             endcap_j1_spacer.stl/.step (print these)
                             endcap_j1_ring_m5_feet_both_sides.stl/.step, endcap_j1_ring_m5_foot_one_side.stl/.step
                             (the ring with M5 mounting feet: print one of these instead of endcap_j1_ring if wanted)
                             endcap_j1_assembly.step (all four in place, for viewing)

Needs CadQuery (pip install cadquery). All sizes in mm.

Frame (same as Hammond's STEP model): tube axis = Z, the tube end face at Z = 0, outside towards +Z.
X = across the tube, Y = up (component side of the board). Seen from outside the cap, +X is to the right.
The board sits in the tube's lowest slot, component side up, J1 end towards this cap, its edge at Z = 0.

What it does (laid out like Hammond's end: a bezel over the tube end with a plate inside it):
- Ring (the bezel): the bezel's outline grown 1 mm each side, a skirt over the outside of the tube end, a web between the tube
  end and the cap (opening the size of the tube's inside, bosses round the tube screws), and a wall round
  the cap's edge, flush with its outer face. The tube screws go through the cap and the web, so they clamp
  both to the tube; the wall holds the cap pieces in place. The ring is a closed loop round the wires.
- Cap: a plate inside the ring, on its web, with two countersunk screw holes into the tube's screw
  channels (counterbored above; a round bulge on each side edge keeps a wall all round the counterbores,
  sitting in a notch in the ring's wall).
- A standard rubber grommet (5/16" ID, 5/8" OD, 7/16" panel hole, 1/16" panel) for the wires. Its inner
  flange is too big for the space above the spacer, so the plate is thick and the inner flange sits in
  a pocket inside it: outer web 1/16" thick with the 7/16" hole, the pocket, then an inner web with a hole
  a little bigger than the grommet's bore.
- The cap is two parts, so it comes off the wires without de-pinning the plug: a C-shaped body (both tube
  screws, the lower half of the grommet seat) and a removable top piece (the part above the grommet's
  centre line, as wide as the grommet pocket). With the top piece out, the grommet lifts out of the body
  with the wires still in it; it does not need slitting. The top piece is a T: its crossbar along the top
  edge sits on shoulders of the body, and an M2.6 screw down through each end of the crossbar threads
  straight into a pilot hole in the body (no inserts). The screw heads sit in counterbores, below the top
  edge, under the ring's wall. The vertical faces (the slot walls and the crossbar ends) are lap joints:
  the inner half of the top piece reaches 1 mm further sideways, under a flap on the outer half of the
  body, so the joint line steps halfway through. When the tube screws pull the body onto the ring, the
  flaps press the top piece onto the ring's web. The horizontal faces are plain.
- A separate spacer on the top of the PCB, reaching past the board's edge through the ring's web to the
  cap's inner face, spanning the full width between J1's two cable-tie slots (its sides line up with the
  slots' inner edges), stopping short of the solder pads. Its top is a funnel: a half-pipe matching the
  grommet bore at the cap, opening out towards the pads, with the trough bottom level with the bore
  bottom all the way. The side walls have one flat top, as high as the far end allows while leaving a
  rim. The wires lie in it; the cable tie goes through the two slots and round the wires, the spacer and
  the board, which holds the spacer in place. It is not joined to the cap, so the cap comes off without
  cutting the tie.
- A lip on each side of the spacer, just past the far end of the tie slot, keeps the strap in place.

Tube and screw sizes were measured from Hammond's 1455D801 STEP model (not included: Hammond's file stays
local, see ../datasheets.md). Board sizes are from ../cb750_brain.kicad_pcb.
"""

from pathlib import Path

import cadquery as cq

# ---- Hammond 1455D801 tube (measured from Hammond's model) --------------------------------------
TUBE_W, TUBE_H, TUBE_R = 42.5, 23.0, 4.0      # outside profile: rounded rectangle
BEZEL_W, BEZEL_H, BEZEL_R = 44.6, 25.1, 5.05  # Hammond bezel outside
SLOT_BOTTOM_Y = -7.97                         # lowest card slot: Y -7.97 .. -6.17, out to X +/-19.75
SCREW_X, SCREW_Y = 17.8, 0.0                  # screw channels
SCREW_D, SCREW_HEAD_D = 3.5, 5.45             # Hammond screw: 3.5 shank, countersunk head ~5.5

# ---- Board (../cb750_brain.kicad_pcb) ---------------------------------------------------------
PCB_T = 1.6
PCB_TOP_Y = SLOT_BOTTOM_Y + PCB_T             # -6.37: board resting on the slot bottom
# J1 (footprint at board (108.2, 120), board 100..178 x 100..138.3). Board Y maps to cap X as
# X = boardY - 119.15 with the J1 end towards +Z (component side up).
J1_CENTRE_X = 120.0 - 119.15                  # +0.85: J1 and its tie slots are centred on board Y = 120
TIE_SLOT_PITCH = 12.0                         # slots at board Y 114 and 126 (1.4 mm wide, 3 mm long)
TIE_SLOT_W = 1.4
TIE_SLOT_LEN = 3.0
TIE_SLOT_FROM_BOARD_END = 0.7                 # slot runs 0.7 .. 3.7 mm in from the board edge
PAD_EDGE_FROM_BOARD_END = 7.2                 # first pad row at 8.2 mm, pads 2.0 mm across

# ---- Cap design parameters ---------------------------------------------------------------------
SKIRT_DEPTH = 3.0                             # ring over the tube outside: Z -3 .. 0 (same as Hammond's bezel)
SKIRT_CLEAR = 0.15                            # per side, skirt to tube
# Ring (the bezel), as Hammond's: a web between the tube end and the cap (with bosses round the tube
# screws), the skirt over the tube, and a wall round the cap's edge, flush with the cap's outer face.
# The tube screws clamp cap and web to the tube; the wall holds the cap's edge. Thicker than Hammond's
# (web 1.4, wall 1.1) for ASA.
RING_GROW = 1.0                               # ring outline this much bigger than Hammond's bezel, each side
RING_W, RING_H, RING_R = BEZEL_W + 2 * RING_GROW, BEZEL_H + 2 * RING_GROW, BEZEL_R + RING_GROW   # 46.6 x 27.1
RING_WEB_T = 1.6
RING_WALL_T = 1.5 + RING_GROW                 # 2.5; skirt 1.9 (Hammond's: wall 1.1, skirt 0.9)
RING_CLEAR = 0.15                             # cap edge to ring wall, per side
RING_BOSS_R = 3.3                             # web round each tube screw
TUBE_IN_W, TUBE_IN_H = 35.5, 20.0             # tube inside (walls at X +/-17.75, floor/ceiling Y +/-10)
# Mounting feet (the _mount ring only): one each side at the bottom, flush with the ring's bottom face,
# for M5 socket-head bolts going down (-Y) into a bracket or plate under the enclosure.
FOOT_LEN = 13.0                               # out from the ring's side
FOOT_T = 6.0                                  # thickness (Y) under the bolt head
FOOT_HOLE_D = 5.5                             # M5 clearance
FOOT_HOLE_FROM_RING = 6.5                     # hole centre out from the ring's side
M5_HEAD_D = 8.5                               # socket head (ISO 4762), for clearance checks
FOOT_GUSSET = 1.5                             # 45 degree gusset between the foot's top and the ring's side
SCREW_SEAT_Z = RING_WEB_T + 3.05              # countersink's top: cone (1.05 deep) 2.0 above the cap's inner face
SCREW_HOLE_D = 3.8                            # clearance for the 3.5 mm screw
CSK_D = 5.9                                   # countersink (head 5.45)
CBORE_R = CSK_D / 2 + 0.2                     # counterbore above the countersink
CAP_LOBE_R = CBORE_R + 0.8                    # round bulge on the cap's side edge at each tube screw: 0.8 mm
                                              # wall round the counterbore (the plate's straight edge alone is
                                              # 0.3 mm short); the ring's wall has a matching notch

SPACER_W = TIE_SLOT_PITCH - TIE_SLOT_W         # 10.6: sides flush with the tie slots' inner edges
SPACER_LEN = 6.0                              # from the tube end face into the tube
SPACER_H = 3.5                                # trough bottom height above the board (sets the grommet height)
SPACER_SEAT_GAP = 0.05                        # spacer bottom just above the board top
SPACER_EDGE_R = 1.2                           # round-over at the far end where the wires bend down to the pads
LIP_CLEAR = 0.2                               # strap channel: slot length + this at the far end
LIP_T = 0.9                                   # lip thickness along the tube
LIP_OUT = 1.2                                 # lip sticks out this far from the spacer side (slot is 1.4 wide)
FUNNEL_R_END = 8.0                            # trough radius at the spacer's far end (bore radius at the plate)
FUNNEL_MIN_RIM = 0.9                          # rim left at the far end, where the funnel is widest

# Grommet: common 5/16" ID x 5/8" OD for a 7/16" hole in 1/16" panel (e.g. Lawson 3430, Heyco and Essentra
# equivalents). Measure yours, especially the flange thickness, and adjust.
GROMMET_ID = 7.94                             # 5/16": takes 14 x 22 AWG (bundle about 5.5 .. 7 mm)
GROMMET_OD = 15.9                             # 5/8"
GROMMET_PANEL_HOLE = 11.7                     # 7/16" (11.11) + print allowance (11.2 printed tight)
GROMMET_PANEL_T = 1.6                         # 1/16"
GROMMET_FLANGE_T = 3.2                        # each flange (assumed; overall height about 8 mm)
GROMMET_POCKET_CLEAR = 0.3                    # pocket over the inner flange: radial and axial
BACK_HOLE_D = GROMMET_ID + 0.7                # hole in the inner web, behind the grommet (same centre)
INNER_WEB_T = 2.6                             # thick enough that the plate takes the join screws' counterbores

# Removable top piece (a T): everything above the grommet axis within the pocket's width, plus a crossbar along the top edge that sits on shoulders of the body.
TOP_HALF_W = None                             # set below: pocket radius, so the grommet lifts out
BAR_HALF_W = 16.0                             # crossbar reaches this far either side of the grommet axis
BAR_Y0 = 6.5                                  # crossbar from here up to the top edge
SPLIT_GAP = 0.1                               # clearance between top piece and body, each face
# Lap joint on the vertical faces only (slot walls, crossbar ends): the top piece's inner half (inside
# mid-plate) reaches LAP_W further sideways, under a flap on the body's outer half. Tightening the tube
# screws pulls the body towards the tube, so the flaps clamp the top piece against the tube end. All the
# faces run along Y, so the top piece still drops in. SPLIT_GAP clearance on the sideways faces; none on
# the lap face itself, so it clamps (raise LAP_PRELOAD to make the top piece stand proud into the flaps).
LAP_W = 1.0
LAP_PRELOAD = 0.0
# Join screws: M2.6 x 10 round head Phillips (a machine screw cutting its own thread), driven down (-Y)
# from the top edge through the crossbar into a pilot hole in the body, at mid-plate thickness. The heads
# sit in counterbores in the crossbar, just below the top edge (the ring's wall covers them).
JOIN_SCREW_X = [J1_CENTRE_X - 11.4, J1_CENTRE_X + 11.4]
JOIN_SCREW_LEN = 10.0
JOIN_CLEAR_D = 3.0                            # M2.6 clearance through the crossbar
JOIN_PILOT_D = 2.2                            # M2.6 pilot in the body; about 1.9 for M2.3, 2.5 for M3
JOIN_HEAD_D, JOIN_HEAD_H = 5.0, 2.0           # round head (measure yours)
JOIN_CBORE_D = JOIN_HEAD_D + 0.4
JOIN_CBORE_DEPTH = JOIN_HEAD_H + 0.2          # head 0.2 below the top edge
JOIN_PILOT_BOTTOM_Y = -3.5                    # takes M2.6 x 10 or x 12

# ---- Derived -------------------------------------------------------------------------------------
SPACER_BOTTOM = PCB_TOP_Y + SPACER_SEAT_GAP
TROUGH_Y = SPACER_BOTTOM + SPACER_H           # -2.82
GROMMET_Y = TROUGH_Y + GROMMET_ID / 2         # bore bottom level with the trough bottom
POCKET_D = GROMMET_OD + 2 * GROMMET_POCKET_CLEAR
POCKET_T = GROMMET_FLANGE_T + GROMMET_POCKET_CLEAR
PLATE_T = INNER_WEB_T + POCKET_T + GROMMET_PANEL_T
TOP_HALF_W = POCKET_D / 2
CAP_Z0 = RING_WEB_T                           # cap's inner face (on the ring's web)
CAP_Z1 = CAP_Z0 + PLATE_T                     # cap's outer face, flush with the ring
CAP_W = RING_W - 2 * (RING_WALL_T + RING_CLEAR)
CAP_H = RING_H - 2 * (RING_WALL_T + RING_CLEAR)
CAP_R = RING_R - (RING_WALL_T + RING_CLEAR)
LAP_Z = CAP_Z0 + PLATE_T / 2                  # the lap's face
TOP_EDGE_Y = CAP_H / 2
JOIN_SEAT_Y = TOP_EDGE_Y - JOIN_CBORE_DEPTH   # under the screw heads
LIP_Z0 = TIE_SLOT_FROM_BOARD_END + TIE_SLOT_LEN + LIP_CLEAR  # 3.9: lip inner face, from the board edge

# Board edge at the tube end (Z = 0), against the ring's web, as tied: spacer ends 1.2 mm short of the
# pads, lips clear too. The spacer reaches past the board edge to the cap's inner face.
assert PAD_EDGE_FROM_BOARD_END - SPACER_LEN >= 1.0
assert LIP_Z0 + LIP_T <= SPACER_LEN - SPACER_EDGE_R + 1e-9
assert GROMMET_Y + POCKET_D / 2 <= TOP_EDGE_Y - 1.0           # >= 1 mm wall above the pocket
assert SCREW_SEAT_Z - (CSK_D - SCREW_HOLE_D) / 2 >= CAP_Z0 + 0.5   # countersink within the cap
assert SCREW_X + CAP_LOBE_R + RING_CLEAR + 1.2 <= RING_W / 2         # ring's wall at the notch
assert FOOT_HOLE_FROM_RING - M5_HEAD_D / 2 - FOOT_GUSSET >= 0.5            # M5 head clears the gusset
assert FOOT_LEN - FOOT_HOLE_FROM_RING - FOOT_HOLE_D / 2 >= 3.0             # wall beyond the M5 hole
assert SKIRT_DEPTH + CAP_Z1 - M5_HEAD_D >= 3.0                             # foot wider than the head
assert J1_CENTRE_X + POCKET_D / 2 < SCREW_X - CSK_D / 2 - 1.0
for x in JOIN_SCREW_X:
    d = abs(x - J1_CENTRE_X)
    assert d - JOIN_PILOT_D / 2 - TOP_HALF_W - SPLIT_GAP >= 1.5           # wall to the slot
    assert d - JOIN_PILOT_D / 2 - TOP_HALF_W - LAP_W - SPLIT_GAP >= 0.8   # wall to the lap
    assert BAR_HALF_W - d - JOIN_CBORE_D / 2 >= 1.0                       # wall, counterbore to crossbar end
    assert (PLATE_T - JOIN_CBORE_D) / 2 >= 1.0                            # walls, counterbore to the faces
    assert JOIN_SEAT_Y - BAR_Y0 >= 2.0 - 1e-9                                   # crossbar under the heads
    assert JOIN_SEAT_Y - JOIN_SCREW_LEN - JOIN_PILOT_BOTTOM_Y >= 1.0      # pilot deeper than the screw
    # pilot clear of the tube screw's counterbore (centre at SCREW_X, SCREW_Y)
    assert abs(abs(x) - SCREW_X) > CSK_D / 2 + 0.2 + JOIN_PILOT_D / 2 + 1.0


def rounded_rect(w, h, r):
    return cq.Sketch().rect(w, h).vertices().fillet(r)


def cap_plate(grow=0.0, z0=None, h=None):
    """The cap plate's outline (rounded rectangle plus a round bulge at each tube screw), extruded; grow
    enlarges it all round (the ring's pocket)."""
    z0 = CAP_Z0 if z0 is None else z0
    h = PLATE_T if h is None else h
    plate = (cq.Workplane("XY").workplane(offset=z0)
             .placeSketch(rounded_rect(CAP_W + 2 * grow, CAP_H + 2 * grow, CAP_R + grow)).extrude(h))
    for x in (-SCREW_X, SCREW_X):
        plate = plate.union(cq.Workplane("XY").workplane(offset=z0).center(x, SCREW_Y)
                            .circle(CAP_LOBE_R + grow).extrude(h))
    return plate


def screw_holes():
    """Through holes (cap and ring web) with the countersink seated SCREW_SEAT_Z above the tube end,
    counterbored above that to the cap's face."""
    cut = None
    for x in (-SCREW_X, SCREW_X):
        c = cq.Workplane("XY").workplane(offset=-0.01).center(x, SCREW_Y).circle(SCREW_HOLE_D / 2).extrude(CAP_Z1 + 0.02)
        h = (CSK_D - SCREW_HOLE_D) / 2                           # 90 degree countersink depth
        cone = cq.Solid.makeCone(SCREW_HOLE_D / 2, CSK_D / 2, h, cq.Vector(x, SCREW_Y, SCREW_SEAT_Z - h))
        c = c.union(cq.Workplane().add(cone))
        c = c.union(cq.Workplane("XY").workplane(offset=SCREW_SEAT_Z).center(x, SCREW_Y)
                    .circle(CBORE_R).extrude(CAP_Z1 - SCREW_SEAT_Z + 0.01))
        cut = c if cut is None else cut.union(c)
    return cut


def funnel_spacer():
    """Spacer whose top is a funnel from the grommet bore (at the cap's inner face, Z = CAP_Z0) out to the
    far end (Z = -SPACER_LEN). Returns the solid and the wall-top height."""
    L, cx, r0 = SPACER_LEN + CAP_Z0, J1_CENTRE_X, GROMMET_ID / 2   # built from Z = 0, moved up at the end
    r_at = lambda z: r0 + (FUNNEL_R_END - r0) * (-z / L)       # trough radius, linear along the spacer
    half_w = SPACER_W / 2 - FUNNEL_MIN_RIM

    r = FUNNEL_R_END                                            # flat wall top: the highest the far end
    flat_top = TROUGH_Y + (r if r <= half_w else r - (r * r - half_w * half_w) ** 0.5)   # allows with the rim
    wall_top = lambda z: flat_top

    def rect_wire(z):
        top = wall_top(z)
        b = SPACER_BOTTOM
        return cq.Wire.makePolygon([cq.Vector(cx - SPACER_W / 2, b, z), cq.Vector(cx + SPACER_W / 2, b, z),
                                    cq.Vector(cx + SPACER_W / 2, top, z), cq.Vector(cx - SPACER_W / 2, top, z)], close=True)
    zs = [-L * i / 12 for i in range(13)]
    outer = cq.Solid.makeLoft([rect_wire(z) for z in zs], True)
    # Trough: loft between the bore circle and the wider end circle, bottoms on one level.
    e = 0.3                                                     # run past both ends; keep the taper exact
    circ = lambda z: cq.Wire.makeCircle(r_at(z), cq.Vector(cx, TROUGH_Y + r_at(z), z), cq.Vector(0, 0, 1))
    trough = cq.Solid.makeLoft([circ(e), circ(-L - e)], True)
    sp = cq.Workplane().add(outer).cut(cq.Workplane().add(trough))
    # Round over the far end where the wires bend down to the pads: remove what lies outside a cylinder
    # (axis across the tube) tangent to the trough bottom and the end face.
    R = SPACER_EDGE_R
    box = cq.Workplane("XY").box(SPACER_W + 1, GROMMET_Y - TROUGH_Y + R + 1, R + 0.1, centered=(True, False, False)) \
        .translate((cx, TROUGH_Y - R, -L - 0.1))
    cyl = cq.Workplane("YZ").workplane(offset=cx - SPACER_W / 2 - 1).center(TROUGH_Y - R, -L + R) \
        .circle(R).extrude(SPACER_W + 2)
    sp = sp.cut(box.cut(cyl)).translate((0, 0, CAP_Z0))
    return sp, wall_top(0)


def build_whole():
    """The cap (without the ring or spacer) in one piece, before splitting."""
    body = cap_plate().cut(screw_holes())

    # Grommet: hole in the inner web, pocket for the inner flange, panel hole in the outer web.
    wp = cq.Workplane("XY").center(J1_CENTRE_X, GROMMET_Y)
    bore = wp.workplane(offset=CAP_Z0 - 0.01).circle(BACK_HOLE_D / 2).extrude(INNER_WEB_T + 0.02)
    pocket = wp.workplane(offset=CAP_Z0 + INNER_WEB_T).circle(POCKET_D / 2).extrude(POCKET_T)
    panel = wp.workplane(offset=CAP_Z1 - GROMMET_PANEL_T - 0.01).circle(GROMMET_PANEL_HOLE / 2).extrude(GROMMET_PANEL_T + 0.02)
    body = body.cut(bore).cut(pocket).cut(panel)
    return body.faces(">Z").edges(cq.selectors.BoxSelector(
        (J1_CENTRE_X - 7, GROMMET_Y - 7, CAP_Z1 - 0.1),
        (J1_CENTRE_X + 7, GROMMET_Y + 7, CAP_Z1 + 0.1))).chamfer(0.3)


def build_ring(feet=()):
    """The bezel: skirt over the tube, web between the tube end and the cap, wall round the cap's edge.
    feet: the sides (-1 = -X, +1 = +X) to add an M5 mounting foot to."""
    ring = (
        cq.Workplane("XY")
        .workplane(offset=-SKIRT_DEPTH)
        .placeSketch(rounded_rect(RING_W, RING_H, RING_R))
        .extrude(SKIRT_DEPTH + CAP_Z1)
    )
    x_side, y_bot, zl = RING_W / 2, -RING_H / 2, SKIRT_DEPTH + CAP_Z1
    for sx in feet:
        # From inside the ring's outline (filling the rounded corner) out to FOOT_LEN past its side;
        # the pockets cut below take back anything inside the ring.
        x0, x1 = x_side - RING_R, x_side + FOOT_LEN
        foot = box(min(sx * x0, sx * x1), max(sx * x0, sx * x1), y_bot, y_bot + FOOT_T, -SKIRT_DEPTH, CAP_Z1)
        g = FOOT_GUSSET
        gusset = (cq.Workplane("XY").workplane(offset=-SKIRT_DEPTH)
                  .polyline([(sx * (x_side - 0.5), y_bot + FOOT_T - 0.01), (sx * (x_side + g), y_bot + FOOT_T - 0.01),
                             (sx * (x_side - 0.5), y_bot + FOOT_T + g + 0.5)]).close().extrude(zl))
        hole = (cq.Workplane("XZ").workplane(offset=-(y_bot - 1))          # XZ normal is -Y
                .center(sx * (x_side + FOOT_HOLE_FROM_RING), (CAP_Z1 - SKIRT_DEPTH) / 2)
                .circle(FOOT_HOLE_D / 2).extrude(-(FOOT_T + 2)))          # up (+Y)
        ring = ring.union(foot).union(gusset).cut(hole)
    skirt_pocket = (
        cq.Workplane("XY")
        .workplane(offset=-SKIRT_DEPTH)
        .placeSketch(rounded_rect(TUBE_W + 2 * SKIRT_CLEAR, TUBE_H + 2 * SKIRT_CLEAR, TUBE_R + SKIRT_CLEAR))
        .extrude(SKIRT_DEPTH)
    )
    cap_pocket = cap_plate(RING_CLEAR, CAP_Z0, PLATE_T + 0.01)
    opening = cq.Workplane("XY").workplane(offset=-0.01).placeSketch(rounded_rect(TUBE_IN_W, TUBE_IN_H, 0.5)) \
        .extrude(CAP_Z0 + 0.02)
    for x in (-SCREW_X, SCREW_X):
        opening = opening.cut(cq.Workplane("XY").workplane(offset=-0.02).center(x, SCREW_Y)
                              .circle(RING_BOSS_R).extrude(CAP_Z0 + 0.04))
    ring = ring.cut(skirt_pocket).cut(cap_pocket).cut(opening)
    for x in (-SCREW_X, SCREW_X):
        ring = ring.cut(cq.Workplane("XY").workplane(offset=-0.05).center(x, SCREW_Y)
                        .circle(SCREW_HOLE_D / 2).extrude(CAP_Z0 + 0.1))
    return ring


def build_spacer():
    """Spacer from the cap's inner face into the tube (towards -Z), resting on the board."""
    body, lip_top = funnel_spacer()
    for side in (-1, 1):
        lip = (
            cq.Workplane("XY")
            .workplane(offset=-LIP_Z0)
            .center(J1_CENTRE_X + side * (SPACER_W / 2 + LIP_OUT / 2 - 0.25), (SPACER_BOTTOM + lip_top) / 2)
            .rect(LIP_OUT + 0.5, lip_top - SPACER_BOTTOM)        # 0.5 overlap into the spacer
            .extrude(-LIP_T)
            .edges("|Z").fillet(0.3)
        )
        body = body.union(lip)
    return body


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def top_region(gx=0.0, gy=None):
    """Space taken by the top piece; gx grows it sideways and gy downwards (gy defaults to gx)."""
    gy = gx if gy is None else gy
    cx, w = J1_CENTRE_X, TOP_HALF_W + gx
    slot = box(cx - w, cx + w, GROMMET_Y - gy, 60, -60, 60)
    bar = box(cx - BAR_HALF_W - gx, cx + BAR_HALF_W + gx, BAR_Y0 - gy, 60, -60, 60)
    return slot.union(bar)


def build():
    """Returns (body, top, spacer, ring), in place."""
    whole = build_whole()
    g = SPLIT_GAP
    # Sideways growth only: laps on the vertical faces, none on the shoulders.
    zl = LAP_Z + LAP_PRELOAD
    flap = whole.intersect(top_region(LAP_W, 0).cut(top_region()).intersect(box(-60, 60, -60, 60, -60, zl)))
    ledge_cut = top_region(LAP_W + g, g).intersect(box(-60, 60, -60, 60, -60, zl))
    top = whole.intersect(top_region()).union(flap)
    body = whole.cut(top_region(g)).cut(ledge_cut)
    z = LAP_Z
    for x in JOIN_SCREW_X:
        clear = cq.Solid.makeCylinder(JOIN_CLEAR_D / 2, 20, cq.Vector(x, BAR_Y0 - 0.01, z), cq.Vector(0, 1, 0))
        cbore = cq.Solid.makeCylinder(JOIN_CBORE_D / 2, 20, cq.Vector(x, JOIN_SEAT_Y, z), cq.Vector(0, 1, 0))
        top = top.cut(cq.Workplane().add(cbore))
        pilot = cq.Solid.makeCylinder(JOIN_PILOT_D / 2, BAR_Y0 - JOIN_PILOT_BOTTOM_Y,
                                      cq.Vector(x, JOIN_PILOT_BOTTOM_Y, z), cq.Vector(0, 1, 0))
        top = top.cut(cq.Workplane().add(clear))
        body = body.cut(cq.Workplane().add(pilot))
    return body, top, build_spacer(), build_ring()


def build_mount_ring(sides=(-1, 1)):
    return build_ring(feet=sides)


if __name__ == "__main__":
    here = Path(__file__).resolve().parent
    body, top, spacer, ring = build()
    for name, part in (("endcap_j1_body", body), ("endcap_j1_top", top), ("endcap_j1_spacer", spacer),
                       ("endcap_j1_ring", ring)):
        cq.exporters.export(part, str(here / f"{name}.step"))
        cq.exporters.export(part, str(here / f"{name}.stl"), tolerance=0.02, angularTolerance=0.1)
        bb = part.val().BoundingBox()
        print(f"{name}: {bb.xlen:.2f} x {bb.ylen:.2f} x {bb.zlen:.2f} mm, volume {part.val().Volume():.0f} mm^3, "
              f"solids {len(part.solids().vals())}")
    ring_m = build_mount_ring()
    ring_m1 = build_mount_ring(sides=(1,))                   # one foot, on the +X side (right, seen from outside)
    for name, part in (("endcap_j1_ring_m5_feet_both_sides", ring_m), ("endcap_j1_ring_m5_foot_one_side", ring_m1)):
        cq.exporters.export(part, str(here / f"{name}.step"))
        cq.exporters.export(part, str(here / f"{name}.stl"), tolerance=0.02, angularTolerance=0.1)
        bb = part.val().BoundingBox()
        print(f"{name}: {bb.xlen:.2f} x {bb.ylen:.2f} x {bb.zlen:.2f} mm, volume {part.val().Volume():.0f} mm^3, "
              f"solids {len(part.solids().vals())}")
    cq.exporters.export(cq.Workplane().add(cq.Compound.makeCompound([body.val(), top.val(), spacer.val(), ring.val()])),
                        str(here / "endcap_j1_assembly.step"))
    print(f"funnel: bore radius {GROMMET_ID / 2:.2f} at the plate -> {FUNNEL_R_END} at the far end, rim at least {FUNNEL_MIN_RIM} mm")
    print(f"lips: strap channel {LIP_Z0:.1f} mm from the board edge, {LIP_T} thick, stick out {LIP_OUT}")
    print(f"spacer {SPACER_W:.1f} wide x {SPACER_H:.1f} high x {SPACER_LEN:.1f} long, centre X {J1_CENTRE_X:+.2f}")
