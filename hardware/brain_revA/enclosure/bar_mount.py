"""
Bar mount for the brain: an end ring with a saddle pad, for a flat bar under the enclosure (1" x 1/8"
aluminium, measured 25.3 x 3.0 mm) running along the tube. One M5 bolt per end through the bar; no holes in
the enclosure.

    python bar_mount.py   -> endcap_ring_bar_saddle.stl/.step  (print two: it fits either end, in place of
                                                              the plain ring)
                             bar_mount_assembly.step         (one end: ring, a piece of bar, bolt and nut,
                                                              for viewing)

Needs CadQuery. All sizes in mm. Same frame as endcap_j1.py: tube axis = Z, tube end face at Z = 0, outside
towards +Z, Y up. The bar runs along Z under the ring's bottom face (Y = -RING_H / 2).

- Pad: under the ring's bottom face, the ring's full width, from the ring's outer face to 5 mm in past the skirt
  (under the tube, clear of it). A channel in its underside takes the bar, so the box can't twist or slide
  sideways on it.
- Bolt: one M5 per end on the centre line, up through the bar into an M5 nyloc nut (DIN 985) in a pocket in
  the pad. The pocket opens at the pad's inner end (towards the middle of the box): slide the nut in before
  fitting the ring; its flats keep it from turning. The bolt tip runs into a blind hole in the ring's bottom
  wall.
- Bar holes: 5.5 mm, BOLT_PITCH apart (printed when run), on the bar's centre line.
"""

from pathlib import Path

import cadquery as cq

from endcap_j1 import CAP_H, CAP_Z1, RING_H, RING_R, RING_W, SKIRT_CLEAR, SKIRT_DEPTH, TUBE_H, box, build_ring, rounded_rect

# ---- Bar (measured) and tube ---------------------------------------------------------------------
BAR_W, BAR_T = 25.3, 3.0
TUBE_LEN = 80.0

# ---- Pad ------------------------------------------------------------------------------------------
CHANNEL_CLEAR = 0.2                  # per side
CHANNEL_W = BAR_W + 2 * CHANNEL_CLEAR
CHANNEL_DEPTH = 1.5                  # keys the box to the bar's edges
PAD_Z0 = -SKIRT_DEPTH - 5.0          # reaches 5 mm in past the skirt, under the tube
PAD_Z1 = CAP_Z1
FLOOR_T = 2.0                        # between the channel and the nut
NUT_AF, NUT_H = 8.0, 5.0             # M5 nyloc, DIN 985
NUT_POCKET_AF, NUT_POCKET_H = NUT_AF + 0.3, NUT_H + 0.3
PAD_T = CHANNEL_DEPTH + FLOOR_T + NUT_POCKET_H   # 8.8; the pocket's roof is the ring's bottom wall
BOLT_Z = (PAD_Z0 + PAD_Z1) / 2
BOLT_HOLE_D = 5.5
BLIND_DEPTH = 1.5                    # into the ring's bottom wall, for the bolt's tip

# ---- Bolt -----------------------------------------------------------------------------------------
WASHER_T = 1.0
BOLT_LEN = 12.0

Y_RING = -RING_H / 2                 # ring's bottom face
Y_PAD = Y_RING - PAD_T               # pad's underside (channel sides)
Y_BAR_TOP = Y_PAD + CHANNEL_DEPTH    # channel bottom
Y_BAR_BOT = Y_BAR_TOP - BAR_T
Y_NUT = Y_BAR_TOP + FLOOR_T          # nut pocket floor
Y_HEAD = Y_BAR_BOT - WASHER_T        # under the bolt head
BOLT_PITCH = TUBE_LEN + 2 * BOLT_Z   # between the two bar holes

_corner = 2 / 3 ** 0.5 * NUT_POCKET_AF / 2                     # pocket centre to corner
assert (PAD_Z1 - BOLT_Z) - _corner >= 3.0                      # wall, pocket to the ring's outer face
assert CHANNEL_DEPTH < BAR_T                                   # bar stands proud: the pad doesn't touch the head
# Blind hole stays 0.3 mm short of the skirt pocket (tube outside) and the cap pocket.
assert (-(TUBE_H / 2 + SKIRT_CLEAR)) - (Y_RING + BLIND_DEPTH) >= 0.3
assert (-(CAP_H / 2 + 0.15)) - (Y_RING + BLIND_DEPTH) >= 0.3
# Bolt: through the nyloc's insert (nut top at Y_NUT + NUT_H), tip inside the blind hole.
_tip = Y_HEAD + BOLT_LEN
assert _tip >= Y_NUT + NUT_H + 0.8 and _tip <= Y_RING + BLIND_DEPTH - 0.2, _tip


def hex_prism(af, h, x, y0, z):
    """Hexagonal prism along Y from y0 up by h, flats facing +-X (corners along Z)."""
    return (cq.Workplane("XZ").workplane(offset=-y0).center(x, z)
            .transformed(rotate=(0, 0, 30)).polygon(6, 2 / 3 ** 0.5 * af).extrude(-h))


def build_saddle_ring():
    ring = build_ring()
    depth = PAD_Z1 - PAD_Z0
    # Pad, plus the ring's rounded bottom corners filled (outside the ring's outline, where the ring is).
    pad = box(-RING_W / 2, RING_W / 2, Y_PAD, Y_RING + RING_R, PAD_Z0, PAD_Z1)
    envelope = (cq.Workplane("XY").workplane(offset=PAD_Z0 - 1)
                .placeSketch(rounded_rect(RING_W, RING_H, RING_R)).extrude(depth + 2))
    pad = pad.cut(envelope.union(box(-RING_W / 2, RING_W / 2, Y_RING, 60, PAD_Z0 - 1, -SKIRT_DEPTH)))
    pad = pad.union(box(-RING_W / 2, RING_W / 2, Y_PAD, Y_RING, PAD_Z0, PAD_Z1))
    body = ring.union(pad)

    body = body.cut(box(-CHANNEL_W / 2, CHANNEL_W / 2, Y_PAD - 1, Y_BAR_TOP, PAD_Z0 - 1, PAD_Z1 + 1))
    hole = cq.Solid.makeCylinder(BOLT_HOLE_D / 2, Y_RING + BLIND_DEPTH - Y_PAD + 1, cq.Vector(0, Y_PAD - 1, BOLT_Z),
                                 cq.Vector(0, 1, 0))
    pocket = hex_prism(NUT_POCKET_AF, NUT_POCKET_H, 0, Y_NUT, BOLT_Z)
    slot = box(-NUT_POCKET_AF / 2, NUT_POCKET_AF / 2, Y_NUT, Y_NUT + NUT_POCKET_H, PAD_Z0 - 1, BOLT_Z)
    body = body.cut(cq.Workplane().add(hole)).cut(pocket).cut(slot)
    return body.faces("<Y").edges("|Z").chamfer(0.5)


def build_bar(length=40.0):
    bar = box(-BAR_W / 2, BAR_W / 2, Y_BAR_BOT, Y_BAR_TOP, PAD_Z0 - length / 2, PAD_Z1 + 5)
    return bar.cut(cq.Workplane().add(cq.Solid.makeCylinder(BOLT_HOLE_D / 2, BAR_T + 2,
                                                            cq.Vector(0, Y_BAR_BOT - 1, BOLT_Z), cq.Vector(0, 1, 0))))


def build_bolt_nut():
    bolt = cq.Solid.makeCylinder(4.25, 5.0, cq.Vector(0, Y_HEAD - 5.0, BOLT_Z), cq.Vector(0, 1, 0)).fuse(
        cq.Solid.makeCylinder(2.4, BOLT_LEN, cq.Vector(0, Y_HEAD, BOLT_Z), cq.Vector(0, 1, 0)))
    nut = hex_prism(NUT_AF, NUT_H, 0, Y_NUT, BOLT_Z).cut(cq.Workplane().add(
        cq.Solid.makeCylinder(2.5, 20, cq.Vector(0, Y_NUT - 5, BOLT_Z), cq.Vector(0, 1, 0)))).val()
    return bolt, nut


if __name__ == "__main__":
    here = Path(__file__).resolve().parent
    ring = build_saddle_ring()
    cq.exporters.export(ring, str(here / "endcap_ring_bar_saddle.step"))
    cq.exporters.export(ring, str(here / "endcap_ring_bar_saddle.stl"), tolerance=0.02, angularTolerance=0.1)
    bb = ring.val().BoundingBox()
    print(f"endcap_ring_bar_saddle: {bb.xlen:.2f} x {bb.ylen:.2f} x {bb.zlen:.2f} mm, "
          f"volume {ring.val().Volume():.0f} mm^3, solids {len(ring.solids().vals())}")
    bolt, nut = build_bolt_nut()
    cq.exporters.export(cq.Workplane().add(cq.Compound.makeCompound([ring.val(), build_bar().val(), bolt, nut])),
                        str(here / "bar_mount_assembly.step"))
    print(f"pad {PAD_T:.1f} thick, channel {CHANNEL_W:.1f} x {CHANNEL_DEPTH}; box bottom to bar top "
          f"{Y_RING - Y_BAR_TOP:.1f} mm")
    print(f"bar holes {BOLT_HOLE_D} mm, {BOLT_PITCH:.1f} mm apart (tube {TUBE_LEN:.0f} long)")
    print(f"M5 x {BOLT_LEN:.0f} with a {WASHER_T} mm washer: tip {_tip - (Y_NUT + NUT_H):+.2f} past the nut, "
          f"{Y_RING + BLIND_DEPTH - _tip:.2f} short of the blind hole's end")
