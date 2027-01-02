"""
Drill template for the two bar holes of bar_mount.py: a block with a channel in its underside that sits over
the bar (it drops over the bar's edges, so it centres itself across it) and two pilot-drill guides, BOLT_PITCH
apart on the bar's centre line.

    python bar_drill_template.py   -> bar_drill_template.stl/.step

Needs CadQuery. All sizes in mm. Frame: the bar runs along Z, Y up, the bar's top face at Y = 0.

- Length = the box's overall length (ring outer face to ring outer face): set the template where you want the
  box and its ends show where the box's ends will be. Notches on both sides mark the middle.
- Guides: pilot-size holes, 10 mm long to keep the drill square. Clamp the template, drill the pilots through
  the guides, take it off, then open the holes to 5.5 mm (or 7/32") with the bar alone. A 5.5 mm drill in a
  printed guide would wear it oversize.
- Print it top face down (the channel facing up): no supports.
"""

from pathlib import Path

import cadquery as cq

from bar_mount import BAR_T, BAR_W, BOLT_PITCH, PAD_Z1, TUBE_LEN
from endcap_j1 import box

CLEAR = 0.2                   # per side, across the bar
CHANNEL_W = BAR_W + 2 * CLEAR
LIP = 2.0                     # how far the sides drop over the bar's edges (less than BAR_T)
WALL = 4.0
TOP_T = 10.0                  # above the bar: the guides' length
PILOT_D = 3.4                 # 1/8" (3.2 mm) drill; printed holes come out a little small
LENGTH = TUBE_LEN + 2 * PAD_Z1
WIDTH = CHANNEL_W + 2 * WALL
NOTCH = 1.2                   # depth of the centre notches

assert LIP < BAR_T


def build_template():
    t = box(-WIDTH / 2, WIDTH / 2, -LIP, TOP_T, -LENGTH / 2, LENGTH / 2)
    t = t.cut(box(-CHANNEL_W / 2, CHANNEL_W / 2, -LIP - 1, 0, -LENGTH / 2 - 1, LENGTH / 2 + 1))
    for z in (-BOLT_PITCH / 2, BOLT_PITCH / 2):
        t = t.cut(cq.Workplane().add(cq.Solid.makeCylinder(PILOT_D / 2, TOP_T + 2, cq.Vector(0, -1, z),
                                                           cq.Vector(0, 1, 0))))
    # Centre marks: V notches down both sides and across the top, at Z = 0.
    for sx in (-1, 1):
        v = (cq.Workplane("XZ").polyline([(sx * WIDTH / 2, -NOTCH), (sx * (WIDTH / 2 - NOTCH), 0),
                                          (sx * WIDTH / 2, NOTCH)]).close()
             .extrude(-(TOP_T + LIP + 2)).translate((0, -LIP - 1, 0)))
        t = t.cut(v)
    v = (cq.Workplane("YZ").polyline([(TOP_T, -NOTCH), (TOP_T - NOTCH, 0), (TOP_T, NOTCH)]).close()
         .extrude(WIDTH + 2).translate((-WIDTH / 2 - 1, 0, 0)))
    t = t.cut(v)
    return t.edges("|Z").chamfer(0.8)


if __name__ == "__main__":
    here = Path(__file__).resolve().parent
    t = build_template()
    cq.exporters.export(t, str(here / "bar_drill_template.step"))
    cq.exporters.export(t, str(here / "bar_drill_template.stl"), tolerance=0.02, angularTolerance=0.1)
    bb = t.val().BoundingBox()
    print(f"bar_drill_template: {bb.xlen:.2f} x {bb.ylen:.2f} x {bb.zlen:.2f} mm, "
          f"volume {t.val().Volume():.0f} mm^3, solids {len(t.solids().vals())}")
    print(f"channel {CHANNEL_W:.1f} wide x {LIP} deep; pilots {PILOT_D} mm, {BOLT_PITCH:.1f} mm apart, "
          f"{LENGTH / 2 - BOLT_PITCH / 2:.2f} mm from each end")
