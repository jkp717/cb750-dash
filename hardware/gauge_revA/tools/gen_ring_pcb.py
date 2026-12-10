"""Ring board Rev A: generate the first PCB draft (outline, stackup, planes, placement) from the schematic.

Run with KiCad's own Python (it has pcbnew), from hardware/:
    F:/KiCad/bin/python.exe gauge_revA/tools/gen_ring_pcb.py ring_revA [--force]

Writes ring_revA/cb750_ring.kicad_pcb. Like the schematic generators it never overwrites an existing board
unless --force is given, and --force is only for a board nobody has opened/edited in KiCad yet.

Geometry (decisions in ../README.md, "Ring board"): angles from 12 o'clock, clockwise positive, seen from the
front (KiCad's top view = front of the gauge). Board centre at (100, 100) mm = display/tube centre.
"""
import math
import os
import re
import subprocess
import sys

import pcbnew

OUT = os.path.abspath(sys.argv[1])
FORCE = '--force' in sys.argv
KICAD = os.path.dirname(os.path.dirname(sys.executable))  # F:/KiCad
CLI = os.path.join(KICAD, 'bin', 'kicad-cli.exe')
STD_FP = os.path.join(KICAD, 'share', 'kicad', 'footprints')
PCB = os.path.join(OUT, 'cb750_ring.kicad_pcb')

CX, CY = 100.0, 100.0
R_IN, R_OUT = 37.6, 42.0  # board edge radii
R_LED = 39.3  # LED row
R_CAP = 41.0  # per-LED 100 nF, outer band
R_J1 = 39.8  # J1 pin row (mid band)
R_ALS = 39.6  # VEML7700 footprint origin (leads outward: sensitive area lands at r ~39.15, on the LED row)
END = 154.0  # board ends at +/-154 deg (panel chin starts at +/-155 deg at the LED radius)
J1_ANG = 121.0
ALS_ANG = -121.0


def mm(v):
    return pcbnew.FromMM(v)


def pt(r, a):
    t = math.radians(a)
    return pcbnew.VECTOR2I(mm(CX + r * math.sin(t)), mm(CY - r * math.cos(t)))


def orient_x_to(vx, vy):
    """KiCad orientation (deg) that turns the footprint's local +x into screen direction (vx, vy)."""
    return math.degrees(math.atan2(-vy, vx))


def tangent(a, d=1):  # clockwise tangent (d=+1) or anticlockwise (d=-1)
    t = math.radians(a)
    return d * math.cos(t), d * math.sin(t)


def outward(a):
    t = math.radians(a)
    return math.sin(t), -math.cos(t)


# ------------------------------------------------------------------------------------------------ netlist
def sexpr(text):
    tok = re.findall(r'\(|\)|"(?:[^"\\]|\\.)*"|[^\s()]+', text)
    stack = [[]]
    for t in tok:
        if t == '(':
            stack.append([])
        elif t == ')':
            x = stack.pop()
            stack[-1].append(x)
        else:
            stack[-1].append(t[1:-1] if t.startswith('"') else t)
    return stack[0][0]


def find(node, key):
    return [c for c in node if isinstance(c, list) and c and c[0] == key]


def one(node, key):
    f = find(node, key)
    return f[0][1] if f else ''


def read_netlist():
    tmp = os.path.join(os.environ.get('TEMP', '.'), 'cb750_ring_pcbgen.net')
    subprocess.run([CLI, 'sch', 'export', 'netlist', '-o', tmp, os.path.join(OUT, 'cb750_ring.kicad_sch')],
                   check=True, capture_output=True)
    root = sexpr(open(tmp, encoding='utf-8').read())
    comps = {}
    for c in find(find(root, 'components')[0], 'comp'):
        sp = find(c, 'sheetpath')[0]
        mpn = [f[2] for f in find(find(c, 'fields')[0], 'field') if len(f) > 2 and one(f, 'name') == 'MPN']
        comps[one(c, 'ref')] = dict(value=one(c, 'value'), fp=one(c, 'footprint'), desc=one(c, 'description'),
                                    mpn=mpn[0] if mpn else '',
                                    path=one(sp, 'tstamps') + one(c, 'tstamps'))
    nets = {}
    for n in find(find(root, 'nets')[0], 'net'):
        for node in find(n, 'node'):
            nets[(one(node, 'ref'), one(node, 'pin'))] = one(n, 'name')
    return comps, nets


# ------------------------------------------------------------------------------------------------ placement
def placement(comps):
    """ref -> (x_mm, y_mm, orientation_deg, back_side). J1 is handled separately (through-hole, flipped)."""
    P = {}
    led_ang = {}
    for ref, c in comps.items():
        if ref.startswith('D'):
            a = float(re.search(r'\(([+-][\d.]+) deg\)', c['desc']).group(1))
            led_ang[ref] = a
            d = -1 if a <= -130 else 1  # left indicators run anticlockwise in the chain (-134, -143, -152)
            # local +x (DI -> DO) along the chain; for d=+1 GND/DI face outward, VDD/DO inward
            P[ref] = (pt(R_LED, a), orient_x_to(*tangent(a, d)), False)
    for ref, c in comps.items():
        m = re.match(r'D(\d+) decoupling', c['desc'])
        if m:  # 0402 along the ring in the outer band, right outside its LED
            a = led_ang['D' + m.group(1)]
            P[ref] = (pt(R_CAP, a), orient_x_to(*tangent(a)), False)
    # 5 V bulk (0603), standing radially on the LED row in the wider gaps between indicator LEDs
    radial = lambda a: orient_x_to(*outward(a))  # local +x (pad 2) outward
    P['C52'] = (pt(R_LED, 138.5), radial(138.5), False)   # right turn / high beam, nearest J1 pin 1 (+5V)
    P['C53'] = (pt(R_LED, 147.5), radial(147.5), False)   # high beam / oil temperature
    P['C54'] = (pt(R_LED, -138.5), radial(-138.5), False)  # left turn / neutral
    # VEML7700 in the left slot, long side along the ring, leads outward (local +y outward)
    P['U1'] = (pt(R_ALS, ALS_ANG), 180.0 - ALS_ANG, False)
    # its supply filter in the gap between the sensor and the first RPM LED (-108), next to VDD (pin 2)
    P['C55'] = (pt(R_LED, -114.6), radial(-114.6), False)
    P['C56'] = (pt(R_LED, -112.3), radial(-112.3), False)
    P['R1'] = (pt(41.3, -113.0), orient_x_to(*tangent(-113.0)), False)
    return P


def load_fp(libid):
    lib, name = libid.split(':')
    path = os.path.join(OUT, 'custom.pretty') if lib == 'custom' else os.path.join(STD_FP, lib + '.pretty')
    fp = pcbnew.FootprintLoad(path, name)
    if fp is None:
        sys.exit(f'footprint not found: {libid}')
    fp.SetFPID(pcbnew.LIB_ID(lib, name))
    return fp


def pad(fp, num):
    return [p for p in fp.Pads() if p.GetNumber() == num][0]


def arc(board, r, a0, a1):
    s = pcbnew.PCB_SHAPE(board)
    s.SetShape(pcbnew.SHAPE_T_ARC)
    s.SetArcGeometry(pt(r, a0), pt(r, (a0 + a1) / 2), pt(r, a1))
    s.SetLayer(pcbnew.Edge_Cuts)
    s.SetWidth(mm(0.05))
    board.Add(s)


def line(board, p0, p1):
    s = pcbnew.PCB_SHAPE(board)
    s.SetShape(pcbnew.SHAPE_T_SEGMENT)
    s.SetStart(p0)
    s.SetEnd(p1)
    s.SetLayer(pcbnew.Edge_Cuts)
    s.SetWidth(mm(0.05))
    board.Add(s)


def plane(board, layer, net):
    z = pcbnew.ZONE(board)
    z.SetLayer(layer)
    z.SetNet(net)
    z.SetIsFilled(False)
    z.SetLocalClearance(mm(0.2))
    z.SetMinThickness(mm(0.15))
    z.SetPadConnection(pcbnew.ZONE_CONNECTION_FULL)
    o = z.Outline()
    o.NewOutline()
    a = -END
    while a <= END + 1e-9:  # outline along the outer edge, back along the inner edge (clipped by the board edge)
        p = pt(R_OUT + 1, a); o.Append(p.x, p.y); a += 2
    a = END
    while a >= -END - 1e-9:
        p = pt(R_IN - 1, a); o.Append(p.x, p.y); a -= 2
    z.SetZoneName(f'{net.GetNetname()} plane')
    board.Add(z)


def main():
    if os.path.exists(PCB) and not FORCE:
        sys.exit(f'{PCB} exists; not overwriting (use --force only on a board nobody has edited)')
    comps, nets = read_netlist()
    board = pcbnew.BOARD()
    board.SetCopperLayerCount(4)
    ds = board.GetDesignSettings()
    ds.SetBoardThickness(mm(1.6))

    netobj = {}
    for name in sorted(set(nets.values())):
        n = pcbnew.NETINFO_ITEM(board, name)
        board.Add(n)
        netobj[name] = n

    # outline: C-shape open at 6 o'clock
    arc(board, R_OUT, -END, END)
    arc(board, R_IN, -END, END)
    line(board, pt(R_IN, END), pt(R_OUT, END))
    line(board, pt(R_IN, -END), pt(R_OUT, -END))

    P = placement(comps)
    missing = set(comps) - set(P) - {'J1'}
    if missing:
        sys.exit(f'no placement for {sorted(missing)}')
    for ref, c in sorted(comps.items()):
        fp = load_fp(c['fp'])
        fp.SetReference(ref)
        fp.SetValue(c['value'])
        fp.SetPath(pcbnew.KIID_PATH(c['path']))
        fp.SetField('MPN', c['mpn'])
        fp.SetField('Description', c['desc'])
        for f in ('MPN', 'Description'):
            fp.GetField(f).SetVisible(False)
            fp.GetField(f).SetLayer(pcbnew.F_Fab)
        fp.Reference().SetVisible(False)  # no room for silk designators on a 4.4 mm ring
        board.Add(fp)
        for p in fp.Pads():
            key = (ref, p.GetNumber())
            if key in nets:
                p.SetNet(netobj[nets[key]])
        if ref == 'J1':
            continue
        pos, ang, _ = P[ref]
        fp.SetPosition(pos)
        fp.SetOrientationDegrees(ang)

    # J1: 2.0 mm 1x7 header on the back, straight row along the ring at r 39.8, centred on +121 deg.
    # Pin 1 (+5V) at the right-turn end, pin 7 (SCL) at the RPM end.
    j1 = board.FindFootprintByReference('J1')
    j1.SetPosition(pt(R_J1, J1_ANG))
    j1.Flip(j1.GetPosition(), pcbnew.FLIP_DIRECTION_TOP_BOTTOM)
    p1, p7 = pad(j1, '1').GetPosition(), pad(j1, '7').GetPosition()
    want = tangent(J1_ANG, -1)  # pin 1 -> pin 7 runs anticlockwise (towards the RPM end)
    have = math.atan2(p7.y - p1.y, p7.x - p1.x)
    rot = math.degrees(math.atan2(want[1], want[0]) - have)
    j1.Rotate(j1.GetPosition(), pcbnew.EDA_ANGLE(-rot, pcbnew.DEGREES_T))
    p4 = pad(j1, '4').GetPosition()
    tgt = pt(R_J1, J1_ANG)
    j1.Move(pcbnew.VECTOR2I(tgt.x - p4.x, tgt.y - p4.y))

    plane(board, pcbnew.In1_Cu, netobj['GND'])
    plane(board, pcbnew.In2_Cu, netobj['+5V'])
    pcbnew.ZONE_FILLER(board).Fill(board.Zones())

    check(board)
    board.Save(PCB)
    print('wrote', PCB)


def check(board):
    """Sanity checks on orientation: GND outward / VDD inward on clockwise-running LEDs, J1 pin order."""
    r = lambda p: math.hypot(pcbnew.ToMM(p.x) - CX, pcbnew.ToMM(p.y) - CY)
    ang = lambda p: math.degrees(math.atan2(pcbnew.ToMM(p.x) - CX, CY - pcbnew.ToMM(p.y)))
    for fp in board.GetFootprints():
        ref = fp.GetReference()
        if ref.startswith('D'):
            g, v, di, do = (pad(fp, n).GetPosition() for n in '2431')
            a_di, a_do = ang(di), ang(do)
            cw = a_do > a_di
            assert cw == (ang(fp.GetPosition()) > -130), ref  # DO downstream along the chain
            assert (r(g) > r(v)) == cw, ref
    j1 = board.FindFootprintByReference('J1')
    assert j1.IsFlipped()
    assert ang(pad(j1, '1').GetPosition()) > ang(pad(j1, '7').GetPosition())
    for fp in board.GetFootprints():
        for p in fp.Pads():
            rr = r(p.GetPosition())
            assert R_IN + 0.5 < rr < R_OUT - 0.5, (fp.GetReference(), p.GetNumber(), rr)


main()
