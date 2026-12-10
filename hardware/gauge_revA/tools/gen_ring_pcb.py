"""Ring board Rev A: generate the first PCB draft (outline, stackup, planes, placement) from the schematic.

Run with KiCad's own Python (it has pcbnew), from hardware/:
    F:/KiCad/bin/python.exe gauge_revA/tools/gen_ring_pcb.py ring_revA [--force]

Writes ring_revA/cb750_ring.kicad_pcb, fully routed and locked: per-LED cells (plane vias, cap links, LED-to-LED
data links) plus fixed lanes for the long runs (B.Cu arcs between the via rows). Freerouting was tried for the long
runs (2026-12-10) and left 3 of 13 unrouted on this narrow ring, so they are scripted too. Like the schematic generators it never overwrites an existing board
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


# The end LEDs (+/-152 deg) sit 1.4 mm from the board end: their caps move 1.5-2 deg back so both cap vias fit.
CAP_SHIFT = {'D3': 150.5, 'D6': -150.0}


def chain_dir(a):
    """+1 where the chain runs clockwise, -1 for the left indicators (-134 -> -143 -> -152)."""
    return -1 if a <= -130 else 1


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
            d = chain_dir(a)  # left indicators run anticlockwise in the chain (-134, -143, -152)
            # local +x (DI -> DO) along the chain; for d=+1 GND/DI face outward, VDD/DO inward
            P[ref] = (pt(R_LED, a), orient_x_to(*tangent(a, d)), False)
    for ref, c in comps.items():
        m = re.match(r'D(\d+) decoupling', c['desc'])
        if m:  # 0402 along the ring in the outer band, right outside its LED; pad 1 (+5V) on the chain's "back" side
            led = 'D' + m.group(1)
            a = led_ang[led]
            d = chain_dir(a)
            a_cap = CAP_SHIFT.get(led, a)
            P[ref] = (pt(R_CAP, a_cap), orient_x_to(*tangent(a_cap, d)), False)
    # 5 V bulk (0603) along the ring in the outer band between indicator LEDs; pads join the neighbouring cells'
    # plane vias (GND pad towards the cell whose GND via is nearer)
    P['C52'] = (pt(R_CAP, 138.5), orient_x_to(*tangent(138.5, -1)), False)  # right turn / high beam (near J1 pin 1)
    P['C53'] = (pt(R_CAP, 147.0), orient_x_to(*tangent(147.0, -1)), False)  # high beam / oil temperature
    P['C54'] = (pt(R_CAP, -138.5), orient_x_to(*tangent(-138.5, 1)), False)  # left turn / neutral
    # VEML7700 in the left slot, long side along the ring, leads outward (local +y outward)
    P['U1'] = (pt(R_ALS, ALS_ANG), 180.0 - ALS_ANG, False)
    # its supply filter in the gap between the sensor and the left turn LED, radial on the LED row, VDD_ALS pads
    # inward (one rail at r 38.6 from U1 pin 2 under the sensor body)
    radial = lambda a: orient_x_to(*outward(a))  # local +x (pad 2) outward
    P['R1'] = (pt(R_LED, -127.3), radial(-127.3) + 180, False)  # pad 2 (VDD_ALS) inward, pad 1 (+3V3) outward
    P['C55'] = (pt(R_LED, -129.2), radial(-129.2), False)       # pad 1 (VDD_ALS) inward
    P['C56'] = (pt(R_LED, -131.1), radial(-131.1), False)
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


# ------------------------------------------------------------------------------------------------ routing
R_VIA_IN = 38.2   # plane vias under the LEDs' inner pads
VIA_OFF = 1.1     # cap plane vias sit this far (mm, along the ring) from the cap centre, beyond each pad
VIA_D, VIA_H = 0.6, 0.3  # JLCPCB standard via (no surcharge)
W_PWR, W_SIG = 0.3, 0.2


def polar(p):
    x, y = pcbnew.ToMM(p.x) - CX, pcbnew.ToMM(p.y) - CY
    return math.hypot(x, y), math.degrees(math.atan2(x, -y))


class Router:
    def __init__(self, board):
        self.b = board
        self.vias = []  # (pos, netname)

    def track(self, p0, p1, w, net, layer=pcbnew.F_Cu):
        if (p0.x - p1.x) ** 2 + (p0.y - p1.y) ** 2 < mm(0.01) ** 2:
            return
        t = pcbnew.PCB_TRACK(self.b)
        t.SetStart(p0)
        t.SetEnd(p1)
        t.SetWidth(mm(w))
        t.SetLayer(layer)
        t.SetNet(net)
        t.SetLocked(True)
        self.b.Add(t)

    def via(self, pos, net):
        v = pcbnew.PCB_VIA(self.b)
        v.SetPosition(pos)
        v.SetViaType(pcbnew.VIATYPE_THROUGH)
        v.SetWidth(mm(VIA_D))
        v.SetDrill(mm(VIA_H))
        v.SetNet(net)
        v.SetLocked(True)
        self.b.Add(v)
        self.vias.append((pos, net.GetNetname()))
        return pos

    def nearest_via(self, pos, netname):
        d = lambda q: (q.x - pos.x) ** 2 + (q.y - pos.y) ** 2
        return min((q for q, n in self.vias if n == netname), key=d)


def route_cells(board):
    """Per-LED cells (locked): plane vias, LED <-> cap links, and the data links between neighbouring LEDs."""
    R = Router(board)
    fps = {f.GetReference(): f for f in board.GetFootprints()}
    leds = sorted((r for r in fps if r.startswith('D')), key=lambda r: int(r[1:]))
    for ref in leds:
        led, cap = fps[ref], fps['C' + ref[1:]]
        pw = [p for p in led.Pads() if p.GetNetname() in ('+5V', 'GND')]
        inner, outer = sorted(pw, key=lambda p: polar(p.GetPosition())[0])
        # inner pad -> plane via straight inward
        a = polar(inner.GetPosition())[1]
        R.track(inner.GetPosition(), R.via(pt(R_VIA_IN, a), inner.GetNet()), W_PWR, inner.GetNet())
        # outer pad -> the cap pad on the same net
        cp = [p for p in cap.Pads() if p.GetNetname() == outer.GetNetname()][0]
        R.track(outer.GetPosition(), cp.GetPosition(), W_PWR, outer.GetNet())
        # each cap pad -> its own plane via, beyond the pad along the ring
        r_c, a_c = polar(cap.GetPosition())
        for p in cap.Pads():
            side = 1 if polar(p.GetPosition())[1] > a_c else -1
            pos = pt(R_CAP, a_c + side * math.degrees(VIA_OFF / R_CAP))
            R.track(p.GetPosition(), R.via(pos, p.GetNet()), W_PWR, p.GetNet())
    # data links between neighbouring LEDs of the same group (the hops between groups are in route_long)
    groups = [leds[0:3], leds[3:6], leds[6:]]
    for g in groups:
        for a_ref, b_ref in zip(g, g[1:]):
            do, di = pad(fps[a_ref], '1'), pad(fps[b_ref], '3')
            assert do.GetNetname() == di.GetNetname(), (a_ref, b_ref)
            R.track(do.GetPosition(), di.GetPosition(), W_SIG, do.GetNet())
    # bulk caps: each pad to the nearest plane via of its net
    for ref in ('C52', 'C53', 'C54'):
        for p in fps[ref].Pads():
            R.track(p.GetPosition(), R.nearest_via(p.GetPosition(), p.GetNetname()), W_PWR, p.GetNet())
    return R


def arc_track(R, r, a0, a1, w, net, layer=pcbnew.B_Cu):
    """Concentric arc track (split into <= 60 deg pieces)."""
    n = max(1, int(math.ceil(abs(a1 - a0) / 60.0)))
    for k in range(n):
        s, e = a0 + (a1 - a0) * k / n, a0 + (a1 - a0) * (k + 1) / n
        t = pcbnew.PCB_ARC(R.b)
        t.SetStart(pt(r, s))
        t.SetMid(pt(r, (s + e) / 2))
        t.SetEnd(pt(r, e))
        t.SetWidth(mm(w))
        t.SetLayer(layer)
        t.SetNet(net)
        t.SetLocked(True)
        R.b.Add(t)


def path(R, pts, w, net, layer=pcbnew.B_Cu):
    """pts: list of (r, a) or ('arc', r, a0, a1). Straight segments between points, arcs where asked."""
    prev = None
    for q in pts:
        if q[0] == 'arc':
            _, r, a0, a1 = q
            if prev is not None:
                R.track(prev, pt(r, a0), w, net, layer)
            arc_track(R, r, a0, a1, w, net, layer)
            prev = pt(r, a1)
        else:
            p = q if isinstance(q, pcbnew.VECTOR2I) else pt(*q)
            if prev is not None:
                R.track(prev, p, w, net, layer)
            prev = p


# B.Cu lanes over the top (between the inner via row at r 38.2 and the cap via row at r 41.0), inner -> outer:
L_HOP1, L_SDA, L_SCL, L_3V3 = 38.75, 39.1, 39.45, 40.45
# left of the RPM bar (no inner vias between -110 and -132 deg) the three inner lanes drop by 0.7 mm, under the
# sensor's pad vias (r 39.45); the D6 -> D7 hop joins at r 40.0
L_HOP1_L, L_SDA_L, L_SCL_L, L_HOP2 = 38.05, 38.4, 38.75, 40.0
R_PADVIA = 39.45  # VEML7700 pad vias, under the body
R_RAIL = 38.6     # VDD_ALS rail (F.Cu) and DAT1/DAT52 (F.Cu) under J1's pins


def route_long(board, R):
    fps = {f.GetReference(): f for f in board.GetFootprints()}
    net = lambda ref, n: pad(fps[ref], n).GetNet()
    pp = lambda ref, n: pad(fps[ref], n).GetPosition()
    pa = lambda ref, n: polar(pp(ref, n))[1]
    j1 = {n: polar(pp('J1', n)) for n in '1234567'}  # (r, a)

    # --- right side: J1 (F.Cu links into the LED chain) ---
    a = pa('D51', '1')  # DAT52: D51 DO (inner) -> under J1's pins on F.Cu -> pin 4
    path(R, [pp('D51', '1'), (R_RAIL, a + 0.8), ('arc', R_RAIL, a + 0.8, j1['4'][1]), pp('J1', '4')],
         W_SIG, net('D51', '1'), pcbnew.F_Cu)
    a = pa('D1', '3')  # DAT1: pin 3 -> F.Cu rail -> up to D1 DI (outer, back side)
    path(R, [pp('J1', '3'), (R_RAIL, j1['3'][1]), ('arc', R_RAIL, j1['3'][1], 131.5), (39.75, a - 0.6), pp('D1', '3')],
         W_SIG, net('D1', '3'), pcbnew.F_Cu)

    # --- the long runs on B.Cu ---
    # SCL: J1 pin 7 -> lane -> sensor pin 1 via
    # SDA: J1 pin 6 -> under pin 7 -> lane -> sensor pin 4 via
    # 3V3: J1 pin 5 -> over pins 6, 7 (r 41.25) -> lane -> R1 via
    # DAT4 (hop 1): D3 DO via -> lane (under J1) -> D4 DI via
    a_d3 = pa('D3', '1')
    hop1_v = R.via(pt(R_VIA_IN, a_d3), net('D3', '1'))
    R.track(pp('D3', '1'), hop1_v, W_SIG, net('D3', '1'), pcbnew.F_Cu)
    a_d4 = pa('D4', '3')
    hop1_e = R.via(pt(R_VIA_IN, a_d4), net('D4', '3'))
    R.track(pp('D4', '3'), hop1_e, W_SIG, net('D4', '3'), pcbnew.F_Cu)

    u1 = {n: pa('U1', n) for n in '1234'}
    scl_v = R.via(pt(R_PADVIA, u1['1']), net('U1', '1'))
    sda_v = R.via(pt(R_PADVIA, u1['4']), net('U1', '4'))
    gnd_v = R.via(pt(R_PADVIA, u1['3']), net('U1', '3'))
    for n, v in (('1', scl_v), ('4', sda_v), ('3', gnd_v)):
        R.track(pp('U1', n), v, W_SIG, net('U1', n), pcbnew.F_Cu)
    a_r1 = polar(fps['R1'].GetPosition())[1]
    v33 = R.via(pt(40.6, a_r1), net('R1', '1'))
    R.track(pp('R1', '1'), v33, W_SIG, net('R1', '1'), pcbnew.F_Cu)

    drop = (-109.7, -110.9)  # lane drop window on the left (after D7's inner via, before the D7 DI via)
    path(R, [hop1_v, (L_HOP1, a_d3 - 0.9), ('arc', L_HOP1, a_d3 - 0.9, drop[0]),
             ('arc', L_HOP1_L, drop[1], a_d4 + 0.6), hop1_e], W_SIG, net('D3', '1'))
    path(R, [pp('J1', '6'), (L_SDA, j1['6'][1] - 1.0), ('arc', L_SDA, j1['6'][1] - 1.0, drop[0] - 0.2),
             ('arc', L_SDA_L, drop[1] - 0.2, u1['4'] + 0.7), sda_v], W_SIG, net('U1', '4'))
    path(R, [pp('J1', '7'), (L_SCL, j1['7'][1] - 1.4), ('arc', L_SCL, j1['7'][1] - 1.4, drop[0] - 0.4),
             ('arc', L_SCL_L, drop[1] - 0.4, u1['1'] + 0.7), scl_v], W_SIG, net('U1', '1'))
    path(R, [pp('J1', '5'), (41.25, j1['5'][1] - 0.9), ('arc', 41.25, j1['5'][1] - 0.9, j1['7'][1] - 1.4),
             (L_3V3, j1['7'][1] - 2.0), ('arc', L_3V3, j1['7'][1] - 2.0, a_r1 + 0.6), v33], W_SIG, net('R1', '1'))

    # DAT7 (hop 2): D6 DO (outer, at the board end) -> via outward -> lane r 40.0 -> via past D7 -> F.Cu to D7 DI
    a_d6 = pa('D6', '1')
    hop2_s = R.via(pt(40.5, a_d6), net('D6', '1'))
    R.track(pp('D6', '1'), hop2_s, W_SIG, net('D6', '1'), pcbnew.F_Cu)
    hop2_e = R.via(pt(39.9, -112.0), net('D7', '3'))
    path(R, [pp('D7', '3'), (39.8, pa('D7', '3') - 0.8), hop2_e], W_SIG, net('D7', '3'), pcbnew.F_Cu)
    path(R, [hop2_s, (L_HOP2, a_d6 + 0.8), ('arc', L_HOP2, a_d6 + 0.8, -112.6), hop2_e], W_SIG, net('D6', '1'))

    # VDD_ALS rail on F.Cu: U1 pin 2 -> under the sensor body -> R1, C55, C56 (their inner pads)
    a2 = pa('U1', '2')
    vnet = net('U1', '2')
    ends = [(ref, n) for ref, n in (('R1', '2'), ('C55', '1'), ('C56', '1'))]
    a_last = pa(*ends[-1])
    path(R, [pp('U1', '2'), (R_RAIL, a2), ('arc', R_RAIL, a2, a_last)], W_SIG, vnet, pcbnew.F_Cu)
    for ref, n in ends:
        R.track(pt(R_RAIL, pa(ref, n)), pp(ref, n), W_SIG, vnet, pcbnew.F_Cu)
    # C55 / C56 GND pads (outer) -> plane vias just outside
    for ref, r_v in (('C55', 40.6), ('C56', 40.95)):
        R.track(pp(ref, '2'), R.via(pt(r_v, pa(ref, '2')), net(ref, '2')), W_PWR, net(ref, '2'), pcbnew.F_Cu)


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

    route_long(board, route_cells(board))

    # inner layers are planes: power type, so the autorouter keeps off them
    board.SetLayerType(pcbnew.In1_Cu, pcbnew.LT_POWER)
    board.SetLayerType(pcbnew.In2_Cu, pcbnew.LT_POWER)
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
