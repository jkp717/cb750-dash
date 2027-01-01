"""
J2 (antenna) end cap for the brain board in a Hammond 1455D801 tube. Work in progress: so far only the ring.

    python endcap_j2.py   -> endcap_j2_ring.stl/.step         (plain)
                             endcap_j2_ring_mount1.stl/.step  (one M5 mounting foot)

Same frame as endcap_j1.py, seen from this end: tube axis = Z, tube end face at Z = 0, outside towards +Z,
X across (+X to the right seen from outside), Y up.

The ring is J1's ring: same tube, same bezel outline, and the J2 cap plate will be made the same thickness
(endcap_j1.PLATE_T), so the ring is built by endcap_j1.build_ring. The plain ring is identical to
endcap_j1_ring. The foot goes on the -X side (left, seen from outside this end), which is the same side of
the box as the foot on endcap_j1_ring_mount1 (+X seen from the J1 end), so a bracket along that side takes
both. It is also the side away from the BLE module's antenna (board Y 104..114, X +5 .. +15 here).
"""

from pathlib import Path

import cadquery as cq

from endcap_j1 import build_ring

if __name__ == "__main__":
    here = Path(__file__).resolve().parent
    for name, part in (("endcap_j2_ring", build_ring()), ("endcap_j2_ring_mount1", build_ring(feet=(-1,)))):
        cq.exporters.export(part, str(here / f"{name}.step"))
        cq.exporters.export(part, str(here / f"{name}.stl"), tolerance=0.02, angularTolerance=0.1)
        bb = part.val().BoundingBox()
        print(f"{name}: {bb.xlen:.2f} x {bb.ylen:.2f} x {bb.zlen:.2f} mm, x {bb.xmin:.2f} .. {bb.xmax:.2f}, "
              f"volume {part.val().Volume():.0f} mm^3, solids {len(part.solids().vals())}")
