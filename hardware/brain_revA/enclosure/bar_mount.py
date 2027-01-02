"""
Bar mount for the brain: an end ring with a saddle pad, and a clamp plate, for a flat bar under the enclosure
(1" x 1/8" aluminium, measured 25.3 x 3.0 mm), running along the tube. No holes in the enclosure or the bar.

    python bar_mount.py   -> endcap_ring_bar_saddle.stl/.step  (print two: it fits either end, in place of
                                                              the plain ring)
                             bar_clamp_plate.stl/.step       (print two)
                             bar_mount_assembly.step         (one end: ring, plate and a piece of bar, for viewing)

Needs CadQuery. All sizes in mm. Same frame as endcap_j1.py: tube axis = Z, tube end face at Z = 0, outside
towards +Z, Y up. The bar runs along Z under the ring's bottom face (Y = -RING_H / 2).

- Pad: under the ring's bottom face, the ring's full width, from the ring's outer face to 5 mm in past the skirt
  (under the tube, clear of it). A channel in its underside takes the bar, so the box can't twist or slide
  sideways on it.
- Bolts: two M5 per end, one each side of the bar, up through the clamp plate into M5 nyloc nuts (DIN 985) in
  pockets in the pad. The pockets open at the pad's sides: slide the nut in and the flats keep it from turning.
  The bolt tip runs into a blind hole in the ring's bottom wall.
- Clamp plate: under the bar, with a rubber strip (1-1.5 mm neoprene, 25 mm wide) between it and the bar. The
  bar sits 1 mm proud of the channel, so the plate squeezes the bar and never bottoms on the pad.
"""

from pathlib import Path

import cadquery as cq

from endcap_j1 import (CAP_H, CAP_Z1, RING_H, RING_R, RING_W, SKIRT_CLEAR, SKIRT_DEPTH, TUBE_H, box,
                       build_ring, rounded_rect)

# ---- Bar (measured) ------------------------------------------------------------------------------
BAR_W, BAR_T = 25.3, 3.0

# ---- Pad ------------------------------------------------------------------------------------------
CHANNEL_CLEAR = 0.2                  # per side
CHANNEL_W = BAR_W + 2 * CHANNEL_CLEAR
CHANNEL_DEPTH = 2.0                  # less than the bar's thickness: the bar stands 1 mm proud
PAD_Z0 = -SKIRT_DEPTH - 5.0          # reaches 5 mm in past the skirt, under the tube
PAD_Z1 = CAP_Z1
FLOOR_T = 2.5                        # under the nut, above the bolt hole's entry
NUT_AF, NUT_H = 8.0, 5.0             # M5 nyloc, DIN 985
NUT_POCKET_AF, NUT_POCKET_H = NUT_AF + 0.3, NUT_H + 0.3
PAD_T = FLOOR_T + NUT_POCKET_H       # 7.8; the pocket's roof is the ring's bottom wall
BOLT_X = 17.5                        # either side of the centre line
BOLT_Z = (PAD_Z0 + PAD_Z1) / 2
BOLT_HOLE_D = 5.5
BLIND_DEPTH = 1.5                    # into the ring's bottom wall, for the bolt's tip

# ---- Clamp plate ----------------------------------------------------------------------------------
PLATE_T = 5.0
RUBBER_T = 1.2                       # rubber as squeezed (1.5 mm strip), for the assembly and bolt length
BOLT_LEN = 16.0

Y_RING = -RING_H / 2                 # ring's bottom face
Y_PAD = Y_RING - PAD_T               # pad's underside
Y_BAR_TOP = Y_PAD + CHANNEL_DEPTH
Y_BAR_BOT = Y_BAR_TOP - BAR_T
Y_PLATE_TOP = Y_BAR_BOT - RUBBER_T
Y_PLATE_BOT = Y_PLATE_TOP - PLATE_T

_corner = 2 / 3 ** 0.5 * NUT_POCKET_AF / 2                     # pocket centre to corner
assert BOLT_X - _corner >= CHANNEL_W / 2 or FLOOR_T - CHANNEL_DEPTH >= 0.5   # nut pocket clear of the channel
assert BOLT_X - BOLT_HOLE_D / 2 - CHANNEL_W / 2 >= 1.5                     # wall, hole to channel
assert RING_W / 2 - BOLT_X - BOLT_HOLE_D / 2 >= 3.0                         # wall, hole to the pad's side
assert (PAD_Z1 - PAD_Z0 - NUT_POCKET_AF) / 2 >= 4.0                         # walls each side of the pocket
# Blind hole stays 0.3 mm short of the skirt pocket (tube outside) and the cap pocket.
assert (-(TUBE_H / 2 + SKIRT_CLEAR)) - (Y_RING + BLIND_DEPTH) >= 0.3
assert (-(CAP_H / 2 + 0.15)) - (Y_RING + BLIND_DEPTH) >= 0.3
# Bolt: through the nyloc's insert, tip inside the blind hole.
_tip = Y_PLATE_BOT + BOLT_LEN
assert _tip >= Y_RING - 0.3 + 0.5 and _tip <= Y_RING + BLIND_DEPTH - 0.2, _tip


def hex_prism(af, h, x, y0, z):
    """Hexagonal prism along Y from y0 up by h, flats facing +-Z (corners along X)."""
    return (cq.Workplane("XZ").workplane(offset=-y0).center(x, z)
            .polygon(6, 2 / 3 ** 0.5 * af).extrude(-h))


def build_saddle_ring():
    ring = build_ring()
    depth = PAD_Z1 - PAD_Z0
    # Pad, plus the ring's rounded bottom corners filled (outside the ring's outline only).
    pad = box(-RING_W / 2, RING_W / 2, Y_PAD, Y_RING + RING_R, PAD_Z0, PAD_Z1)
    envelope = (cq.Workplane("XY").workplane(offset=PAD_Z0 - 1)
                .placeSketch(rounded_rect(RING_W, RING_H, RING_R)).extrude(depth + 2))
    pad = pad.cut(envelope.union(box(-RING_W / 2, RING_W / 2, Y_RING, 60, PAD_Z0 - 1, -SKIRT_DEPTH)))
    # Corners filled only where the ring is (Z >= -SKIRT_DEPTH); beyond the skirt the pad stays flat-topped.
    pad = pad.union(box(-RING_W / 2, RING_W / 2, Y_PAD, Y_RING, PAD_Z0, PAD_Z1))
    body = ring.union(pad)

    body = body.cut(box(-CHANNEL_W / 2, CHANNEL_W / 2, Y_PAD - 1, Y_PAD + CHANNEL_DEPTH, PAD_Z0 - 1, PAD_Z1 + 1))
    for sx in (-1, 1):
        x = sx * BOLT_X
        hole = cq.Solid.makeCylinder(BOLT_HOLE_D / 2, PAD_T + BLIND_DEPTH + 1, cq.Vector(x, Y_PAD - 1, BOLT_Z),
                                     cq.Vector(0, 1, 0))
        y0 = Y_PAD + FLOOR_T
        pocket = hex_prism(NUT_POCKET_AF, NUT_POCKET_H, x, y0, BOLT_Z)
        slot = box(min(x, sx * (RING_W / 2 + 1)), max(x, sx * (RING_W / 2 + 1)), y0, y0 + NUT_POCKET_H,
                   BOLT_Z - NUT_POCKET_AF / 2, BOLT_Z + NUT_POCKET_AF / 2)
        body = body.cut(cq.Workplane().add(hole)).cut(pocket).cut(slot)
    return body


def build_clamp_plate():
    plate = (box(-RING_W / 2, RING_W / 2, Y_PLATE_BOT, Y_PLATE_TOP, PAD_Z0, PAD_Z1)
             .edges("|Y").fillet(2.0))
    for sx in (-1, 1):
        plate = plate.cut(cq.Workplane().add(cq.Solid.makeCylinder(
            BOLT_HOLE_D / 2, PLATE_T + 2, cq.Vector(sx * BOLT_X, Y_PLATE_BOT - 1, BOLT_Z), cq.Vector(0, 1, 0))))
    return plate.faces(">Y or <Y").edges().chamfer(0.5)


def build_bar(length=40.0):
    return box(-BAR_W / 2, BAR_W / 2, Y_BAR_BOT, Y_BAR_TOP, PAD_Z0 - length / 2, PAD_Z1 + 5)


if __name__ == "__main__":
    here = Path(__file__).resolve().parent
    ring, plate, bar = build_saddle_ring(), build_clamp_plate(), build_bar()
    for name, part in (("endcap_ring_bar_saddle", ring), ("bar_clamp_plate", plate)):
        cq.exporters.export(part, str(here / f"{name}.step"))
        cq.exporters.export(part, str(here / f"{name}.stl"), tolerance=0.02, angularTolerance=0.1)
        bb = part.val().BoundingBox()
        print(f"{name}: {bb.xlen:.2f} x {bb.ylen:.2f} x {bb.zlen:.2f} mm, volume {part.val().Volume():.0f} mm^3, "
              f"solids {len(part.solids().vals())}")
    cq.exporters.export(cq.Workplane().add(cq.Compound.makeCompound([ring.val(), plate.val(), bar.val()])),
                        str(here / "bar_mount_assembly.step"))
    print(f"pad {PAD_T:.1f} thick, channel {CHANNEL_W:.1f} x {CHANNEL_DEPTH}, bolts at X +/-{BOLT_X}, "
          f"bolt tip {_tip - Y_RING:+.2f} from the ring's bottom face (nut top at -0.3, blind hole to +{BLIND_DEPTH})")
    print(f"box bottom to bar top: {Y_RING - Y_BAR_TOP:.1f} mm")
