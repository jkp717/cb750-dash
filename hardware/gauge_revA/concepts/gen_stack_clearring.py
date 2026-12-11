"""Gauge stack, clear light-guide ring variant (concept, not decided): half section and front view.

    py -3 gen_stack_clearring.py [preview-dir]

Writes stack_clearring_section.svg and stack_clearring_front.svg next to this script; with a directory also writes
PNG previews there (needs Pillow). Compare with stack_revA.svg (gen_stack.py, ring board version v5).

Idea: no ring board. The face LEDs sit on the main board (reverse-mount, on the rear, shining forward through holes).
One printed clear-resin C-ring sits on the main board, carries the display on a ledge, and acts as the light guides:
one segmented finger per LED rises beside the display, a 45 deg face at its top turns the light inward, and a thin
lip over the display's 2 mm black dead border brings the light window in to r ~35.5-37.8. That frees the bezel to
r 38.0-44.45 (6.45 mm wide) with no overhang. The whole part is coated matte black except the sanded entry face
(over each LED) and exit face (top, frosted = diffuser); slots between fingers stop the RPM LEDs bleeding together.
z = 0 is the main board's front face; + is towards the rider.
"""
import math
import os
import sys

# ------------------------------------------------------------------------------------------ dimensions (mm)
T_MAIN = 1.6
T_BASE = 1.0          # ring base flange = display ledge (display back sits on it)
T_DISP = 3.96         # DLC-T2.8CHR#1 module
R_GLASS = 37.07
R_ACTIVE = 35.07      # display active area (2.00 mm black dead border outside it)
LIP_CLR = 0.2         # display glass front -> lip underside (never touching)
T_LIP = 0.8           # lip over the dead border
R_LIP_IN = 35.3       # lip inner edge: active area + ~0.2 print/placement tolerance
R_FIN_IN = 37.4       # finger inner wall (glass + 0.33 clearance), coated black towards the display
R_FIN_OUT = 40.4      # finger outer face
CHAMFER = 2.2         # 45 deg turning face at the finger's outer top corner
R_WEB_IN = 41.0       # outer web (holds the fingers together, also centres the ring in the tube)
R_RING_OUT = 42.5
R_LEDGE_IN = 33.0     # display ledge inner edge (under the display's back)
R_LED = 38.9          # LED centre radius on the main board
LED_W, LED_H = 2.8, 1.5   # reverse-mount LED body on the rear (tangential size 2.8; check the datasheet)
R_HOLE = 1.2          # half-width of the light hole through the main board
R_WIN_IN, R_WIN_OUT = 35.5, 37.8   # clear/frosted windows in the lens back mask
R_BEZEL_IN = 38.0
R_BOARD = 42.0
R_TUBE_IN, R_TUBE_OUT = 42.8, 44.45
R_LENS = 42.6         # lens sits inside the tube on the ring top
T_LENS, T_GASKET, T_BEZEL = 2.5, 1.0, 2.5
REAR_PARTS = 2.5
GAP_BACK = 12.0
T_PLATE = 1.5

# face layout (angles from 12 o'clock, + clockwise seen from the front), as in the README
N_RPM, RPM_SPAN = 45, 108.0
INDICATORS = [(134, '#2c2'), (143, '#36f'), (152, '#f90'), (-134, '#2c2'), (-143, '#2c2'), (-152, '#e22')]
SENSOR_ANG = -121.0
RING_END = 153.0      # C-ring ends (gap at 6 o'clock for the display chin and FPC)
SLOT = 0.6            # slot between fingers
CHIN_HALF_W = 16.5    # display chin, ~33 mm wide (shape assumed: rectangle)
CHIN_BOTTOM = 78.93 - R_GLASS   # 41.86 from the centre
FPC_HALF_W = 10.25

# v5 (ring board) numbers for the comparison note
V5 = dict(tube=27.7, overall=32.7, bezel=3.45, gap=0.5)

# variants: 'lip' = v1 (light turned inward over the dead border); 'straight' = v2 (no lip, straight fingers
# beside the display, ~5 mm bezel, display 0.5 mm behind the lens as in v5)
LIP = True
GAP_STRAIGHT = 0.5
VARIANTS = {
    'lip': dict(LIP=True),
    # v2 is a comb: base flange + one finger per LED from r 37.4 out to the ring OD, slots open at the outer edge
    # and 0.5 into the flange; no outer web. R_FIN_OUT here is only the outer edge of the clear exit face.
    'straight': dict(LIP=False, R_FIN_OUT=39.4, R_WEB_IN=None, R_LED=38.4, R_HOLE=1.0,
                     R_WIN_IN=37.5, R_WIN_OUT=39.3, R_BEZEL_IN=39.45),
}
BASE = {k: globals()[k] for k in ('LIP', 'R_FIN_OUT', 'R_WEB_IN', 'R_LED', 'R_HOLE', 'R_WIN_IN', 'R_WIN_OUT', 'R_BEZEL_IN')}
RESULTS = {}


def use(name):
    """Set the dimension globals for a variant and recompute the derived numbers."""
    g = globals()
    g.update(BASE)
    g.update(VARIANTS[name])
    g['VARIANT'] = name
    g['Z_DISP_B'] = T_BASE
    g['Z_DISP_F'] = Z_DISP_B + T_DISP
    g['Z_LIP_B'] = Z_DISP_F + LIP_CLR
    g['Z_TOP'] = Z_LIP_B + T_LIP if LIP else Z_DISP_F + GAP_STRAIGHT   # ring top = lens back
    g['Z_LENS_F'] = Z_TOP + T_LENS
    g['Z_RIM'] = Z_LENS_F                 # tube front rim flush with the lens front
    g['Z_FRONT'] = Z_RIM + T_GASKET + T_BEZEL
    g['Z_MAIN_R'] = -T_MAIN
    g['Z_PLATE_IN'] = Z_MAIN_R - GAP_BACK
    g['Z_TUBE_B'] = Z_PLATE_IN - T_PLATE
    g['Z_BACK'] = Z_TUBE_B - T_PLATE
    g['TUBE_LEN'] = Z_RIM - Z_TUBE_B
    g['OVERALL'] = Z_FRONT - Z_BACK
    g['BEZEL_W'] = R_TUBE_OUT - R_BEZEL_IN
    g['GAP_LENS'] = Z_TOP - Z_DISP_F
    RESULTS[name] = dict(tube=round(TUBE_LEN, 1), overall=round(OVERALL, 1), bezel=round(BEZEL_W, 2),
                         gap=round(GAP_LENS, 2))


def rpm_angles():
    return [-RPM_SPAN + i * 2 * RPM_SPAN / (N_RPM - 1) for i in range(N_RPM)]


def ramp(i):
    t = i / (N_RPM - 1)
    if t < 0.6:
        return '#2c2'
    return '#fc0' if t < 0.85 else '#e22'


# ------------------------------------------------------------------------------------------ drawing primitives
class Canvas:
    def __init__(self, w, h):
        self.w, self.h, self.items = int(w), int(h), []

    def poly(self, pts, fill, stroke='#333', sw=0.6):
        self.items.append(('poly', pts, fill, stroke, sw))

    def rect(self, x0, y0, x1, y1, fill, stroke='#333', sw=0.6):
        self.poly([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], fill, stroke, sw)

    def line(self, pts, color='#888', width=1.0, dash=False):
        self.items.append(('line', pts, color, width, dash))

    def text(self, x, y, s, size=11, anchor='start', color='#111'):
        self.items.append(('text', x, y, s, size, anchor, color))

    def vtext(self, x, y, s, color='#06c'):
        self.items.append(('vtext', x, y, s, color))

    def svg(self):
        o = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{self.w}" height="{self.h}" '
             f'viewBox="0 0 {self.w} {self.h}" font-family="Segoe UI, Arial, sans-serif">'
             f'<rect width="{self.w}" height="{self.h}" fill="#fff"/>']
        for it in self.items:
            k = it[0]
            if k == 'poly':
                _, pts, f, s, sw = it
                p = ' '.join(f'{x:.1f},{y:.1f}' for x, y in pts)
                o.append(f'<polygon points="{p}" fill="{f}" stroke="{s}" stroke-width="{sw}"/>')
            elif k == 'line':
                _, pts, c, w, d = it
                p = ' '.join(f'{x:.1f},{y:.1f}' for x, y in pts)
                o.append(f'<polyline points="{p}" fill="none" stroke="{c}" stroke-width="{w}"'
                         + (' stroke-dasharray="5 3"' if d else '') + '/>')
            elif k == 'text':
                _, x, y, s, size, a, c = it
                o.append(f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size}" text-anchor="{a}" fill="{c}">{s}</text>')
            elif k == 'vtext':
                _, x, y, s, c = it
                o.append(f'<text x="{x:.1f}" y="{y:.1f}" font-size="11" text-anchor="middle" fill="{c}" '
                         f'transform="rotate(-90 {x:.1f} {y:.1f})">{s}</text>')
        o.append('</svg>')
        return '\n'.join(o)

    def png(self, path):
        from PIL import Image, ImageDraw, ImageFont
        im = Image.new('RGB', (self.w, self.h), 'white')
        d = ImageDraw.Draw(im)
        try:
            font = ImageFont.truetype('arial.ttf', 12)
        except OSError:
            font = ImageFont.load_default()
        for it in self.items:
            k = it[0]
            if k == 'poly':
                _, pts, f, s, sw = it
                d.polygon(pts, fill=f, outline=None if s == 'none' else s)
            elif k == 'line':
                _, pts, c, w, dash = it
                if dash:
                    for a, b in zip(pts, pts[1:]):
                        L = math.dist(a, b)
                        n = max(1, int(L / 8))
                        for j in range(0, n, 2):
                            t0, t1 = j / n, min(1, (j + 1) / n)
                            d.line([(a[0] + (b[0] - a[0]) * t0, a[1] + (b[1] - a[1]) * t0),
                                    (a[0] + (b[0] - a[0]) * t1, a[1] + (b[1] - a[1]) * t1)], fill=c, width=max(1, int(w)))
                else:
                    d.line(pts, fill=c, width=max(1, int(round(w))))
            elif k == 'text':
                _, x, y, s, size, a, c = it
                tw = d.textlength(s, font=font)
                x0 = x - (tw / 2 if a == 'middle' else tw if a == 'end' else 0)
                d.text((x0, y - 11), s, fill=c, font=font)
            elif k == 'vtext':
                _, x, y, s, c = it
                tw = d.textlength(s, font=font)
                lay = Image.new('RGBA', (int(tw) + 4, 16), (255, 255, 255, 0))
                ImageDraw.Draw(lay).text((2, 0), s, fill=c, font=font)
                lay = lay.rotate(90, expand=True)
                im.paste(lay, (int(x - 14), int(y - lay.size[1] / 2)), lay)
        im.save(path)


def spread(ys, gap, lo=None):
    """Push label y positions apart (sorted order kept) so neighbours are at least `gap` apart."""
    order = sorted(range(len(ys)), key=lambda i: ys[i])
    out = list(ys)
    prev = lo
    for i in order:
        if prev is not None and out[i] < prev + gap:
            out[i] = prev + gap
        prev = out[i]
    return out


# ------------------------------------------------------------------------------------------ half section
def section():
    S = 19.0
    X0, Y0 = 120, 50
    c = Canvas(X0 + 46 * S + 520, Y0 + OVERALL * S + 90)
    X = lambda r: X0 + r * S
    Y = lambda z: Y0 + (Z_FRONT - z) * S
    P = lambda pts: [(X(r), Y(z)) for r, z in pts]
    rect = lambda r0, z0, r1, z1, f, s='#333': c.rect(X(r0), Y(max(z0, z1)), X(r1), Y(min(z0, z1)), f, s)
    labels = []

    def callout(r, z, s, dy=0):
        labels.append((r, z, s, dy))

    # front: bezel ring + gasket on the tube rim and the lens edge
    rect(R_BEZEL_IN, Z_RIM + T_GASKET, R_TUBE_OUT, Z_FRONT, '#777')
    callout(43.5, Z_RIM + T_GASKET + T_BEZEL / 2, f'bezel ring {T_BEZEL:g}, flush with the tube; r {R_BEZEL_IN:g}-{R_TUBE_OUT:g} = {BEZEL_W:.2f} wide')
    rect(R_BEZEL_IN, Z_RIM, R_TUBE_OUT, Z_RIM + T_GASKET, '#444')
    callout(43.0, Z_RIM + T_GASKET / 2, f'gasket / VHB {T_GASKET:g}: bezel to lens edge and tube rim')
    rect(0, Z_TOP, R_LENS, Z_LENS_F, '#cde8f5')
    callout(20, Z_TOP + T_LENS * 0.6, f'lens {T_LENS:g}, inside the tube, sits on the ring top', -8)
    # lens back mask: black except the display window and the LED windows
    m = 0.22
    rect(R_ACTIVE, Z_TOP, R_WIN_IN, Z_TOP + m, '#000', '#000')
    rect(R_WIN_OUT, Z_TOP, R_LENS, Z_TOP + m, '#000', '#000')
    rect(R_WIN_IN, Z_TOP, R_WIN_OUT, Z_TOP + m, '#fffbe0', '#999')
    callout(36.6, Z_TOP + m / 2, f'lens back mask: black; LED window r {R_WIN_IN:g}-{R_WIN_OUT:g}', -2)

    # display
    rect(0, Z_DISP_B, R_GLASS, Z_DISP_F, '#334')
    rect(R_ACTIVE, Z_DISP_F - 0.25, R_GLASS, Z_DISP_F, '#000', '#000')
    c.text(X(12), Y((Z_DISP_B + Z_DISP_F) / 2) + 4, f'display {T_DISP:g}  (active to r {R_ACTIVE:g}, black border to {R_GLASS:g})', color='#fff')

    # clear ring, section through an LED finger
    if LIP:
        ring = [(R_LEDGE_IN, 0), (R_RING_OUT, 0), (R_RING_OUT, Z_TOP), (R_WEB_IN, Z_TOP), (R_WEB_IN, T_BASE),
                (R_FIN_OUT, T_BASE), (R_FIN_OUT, Z_TOP - CHAMFER), (R_FIN_OUT - CHAMFER, Z_TOP), (R_LIP_IN, Z_TOP),
                (R_LIP_IN, Z_LIP_B), (R_FIN_IN, Z_LIP_B), (R_FIN_IN, T_BASE), (R_LEDGE_IN, T_BASE)]
        exit_face = (R_LIP_IN, R_FIN_OUT - CHAMFER)
    else:
        ring = [(R_LEDGE_IN, 0), (R_RING_OUT, 0), (R_RING_OUT, Z_TOP), (R_FIN_IN, Z_TOP), (R_FIN_IN, T_BASE),
                (R_LEDGE_IN, T_BASE)]
        exit_face = (R_FIN_IN, R_FIN_OUT)
    c.poly(P(ring), '#d8f4ff', '#000', 2.2)          # black coat drawn as the heavy outline
    # uncoated faces: entry (over the LED) and exit (top, frosted)
    c.line(P([(R_LED - R_HOLE, 0), (R_LED + R_HOLE, 0)]), '#ffd24a', 3.2)
    c.line(P([(exit_face[0], Z_TOP), (exit_face[1], Z_TOP)]), '#ffd24a', 3.2)
    if LIP:
        c.line(P([(R_FIN_OUT, Z_TOP - CHAMFER), (R_FIN_OUT - CHAMFER, Z_TOP)]), '#bbb', 3.2)
        c.line(P([(R_LED + 0.3, 0.2), (R_LED + 0.3, Z_TOP - CHAMFER + 0.2), (R_FIN_IN + 0.15, Z_TOP - CHAMFER + 0.2),
                  (R_FIN_IN - 0.6, Z_TOP - 0.1)]), '#f60', 1.2, True)
        callout(R_LIP_IN + 0.2, Z_TOP - T_LIP / 2, f'lip {T_LIP:g} over the dead border, inner edge r {R_LIP_IN:g} ({LIP_CLR:g} above the glass)', 22)
        callout((R_FIN_IN + R_FIN_OUT) / 2 + 0.6, Z_TOP - CHAMFER / 2 + 0.3, f'45° turning face (polished, or white paint behind)', -16)
    else:
        c.line(P([(R_LED, 0.2), (R_LED, Z_TOP - 0.1)]), '#f60', 1.2, True)
        callout(R_FIN_IN, Z_TOP - GAP_LENS / 2, f'finger top flush with the lens back, {GAP_LENS:g} above the display glass; inner face black', 22)
    if LIP:
        callout((R_FIN_IN + R_FIN_OUT) / 2, 2.4, f'clear resin finger r {R_FIN_IN:g}-{R_FIN_OUT:g}, one per LED; slots {SLOT:g} between', 10)
        callout(R_RING_OUT, 3.2, f'outer web r {R_WEB_IN:g}-{R_RING_OUT:g}: joins the fingers, centres the ring in the tube', 22)
    else:
        callout((R_FIN_IN + R_RING_OUT) / 2 + 1.0, 2.4, f'comb finger r {R_FIN_IN:g}-{R_RING_OUT:g}, one per LED; outer ends centre it in the tube', 10)
        callout((R_FIN_IN + R_RING_OUT) / 2 + 1.5, Z_TOP - 0.05, f'top under the bezel coated black; clear exit only r {R_FIN_IN:g}-{R_FIN_OUT:g}', 4)
        callout(R_RING_OUT - 0.3, T_BASE * 0.75, f'slots {SLOT:g} between fingers, open at the outer edge, 0.5 into the flange', 22)
    callout(35.0, T_BASE / 2, f'base flange {T_BASE:g} = display ledge (from r {R_LEDGE_IN:g})', 40)

    # main board with the light hole, LED on the rear
    rect(0, Z_MAIN_R, R_LED - R_HOLE, 0, '#2a7d2a')
    rect(R_LED + R_HOLE, Z_MAIN_R, R_BOARD, 0, '#2a7d2a')
    rect(R_LED - LED_W / 2, Z_MAIN_R - LED_H, R_LED + LED_W / 2, Z_MAIN_R + 0.6, '#e33')
    callout(R_BOARD, -T_MAIN / 2, f'main board {T_MAIN:g}, Ø{2 * R_BOARD:g}; light hole at r {R_LED:g}', -4)
    callout(R_LED + LED_W / 2, Z_MAIN_R - LED_H / 2, 'reverse-mount addressable LED on the rear, through the hole (e.g. SK6812MINI-E)', 6)
    for r0, w in ((6, 5), (16, 4), (27, 5.5)):
        rect(r0, Z_MAIN_R - REAR_PARTS, r0 + w, Z_MAIN_R, '#555')
    rect(24, Z_PLATE_IN, 25.5, Z_MAIN_R - 0.0, '#c8b273')
    callout(25.5, Z_PLATE_IN + 4, f'standoff {GAP_BACK:g} + foam/wave washer (takes the length tolerance)')
    rect(10, Z_PLATE_IN, 18, Z_PLATE_IN + 5.5, '#888')
    c.text(X(10.3), Y(Z_PLATE_IN + 2.5), 'gland nut', 10, color='#fff')
    rect(0, Z_TUBE_B, 42.7, Z_PLATE_IN, '#9aa'); callout(42, (Z_TUBE_B + Z_PLATE_IN) / 2, f'back plate inner disc {T_PLATE:g}')
    rect(0, Z_BACK, R_TUBE_OUT, Z_TUBE_B, '#9aa'); callout(44, (Z_BACK + Z_TUBE_B) / 2, f'back plate outer disc {T_PLATE:g}')
    rect(R_TUBE_IN, Z_TUBE_B, R_TUBE_OUT, Z_RIM, '#444')

    # callouts (right-hand label column)
    xl = X(46) + 40
    ys = spread([Y(z) for r, z, s, dy in labels], 19)
    for (r, z, s, dy), y in zip(labels, ys):
        c.line([(X(r), Y(z)), (X(46), Y(z)), (xl - 4, y)], '#888')
        c.text(xl, y + 4, s)

    # axis, dimensions
    c.line([(X(0), Y(Z_FRONT) - 10), (X(0), Y(Z_BACK) + 10)], '#c00', 1, True)
    c.text(X(0) + 4, Y(Z_FRONT) - 14, 'centre line', 10, color='#c00')
    xd = X(0) - 40
    for z0, z1, s in ((Z_TUBE_B, Z_RIM, f'tube {TUBE_LEN:.1f}'), (Z_BACK, Z_FRONT, f'overall {OVERALL:.1f}')):
        c.line([(xd, Y(z0)), (xd, Y(z1))], '#06c')
        c.line([(xd - 4, Y(z0)), (xd + 4, Y(z0))], '#06c'); c.line([(xd - 4, Y(z1)), (xd + 4, Y(z1))], '#06c')
        c.vtext(xd - 6, (Y(z0) + Y(z1)) / 2, s)
        xd += 22
    yb = Y(Z_FRONT) - 18
    c.line([(X(R_BEZEL_IN), yb), (X(R_TUBE_OUT), yb)], '#06c')
    c.line([(X(R_BEZEL_IN), yb - 4), (X(R_BEZEL_IN), yb + 4)], '#06c'); c.line([(X(R_TUBE_OUT), yb - 4), (X(R_TUBE_OUT), yb + 4)], '#06c')
    c.text((X(R_BEZEL_IN) + X(R_TUBE_OUT)) / 2, yb - 6, f'bezel {BEZEL_W:.2f}', 11, 'middle', '#06c')

    c.text(X(0), c.h - 46, f'Clear light-guide ring variant ({VARIANT}), half section through an LED (front at top). z = 0 is the main board front. mm. '
           f'Concept, not decided (2026-12-11).', 11)
    other = 'straight' if LIP else 'lip'
    o = RESULTS.get(other)
    c.text(X(0), c.h - 28, f'This ({VARIANT}): tube {TUBE_LEN:.1f}, overall {OVERALL:.1f}, bezel {BEZEL_W:.2f}, display to lens {GAP_LENS:.1f}.   '
           + (f'{other}: tube {o["tube"]}, overall {o["overall"]}, bezel {o["bezel"]}, gap {o["gap"]}.   ' if o else '')
           + f'v5 ring board: tube {V5["tube"]}, overall {V5["overall"]}, bezel {V5["bezel"]}, gap {V5["gap"]}.', 11)
    c.text(X(0), c.h - 10, 'Heavy black outline = black coat. Yellow = sanded clear faces (LED entry, frosted exit).' + (' Grey = turning face.' if LIP else '') + ' Orange dashes = light path.', 11)
    return c


# ------------------------------------------------------------------------------------------ front view
def front():
    S = 7.5
    CX, CY = 400 + 46 * S, 60 + 46 * S
    c = Canvas(CX + 46 * S + 520, CY + 46 * S + 110)
    F = lambda x, y: (CX + x * S, CY - y * S)

    def pol(a, r):   # angle from 12 o'clock, clockwise
        t = math.radians(a)
        return F(r * math.sin(t), r * math.cos(t))

    def circle(r, n=180):
        return [pol(360 * i / n, r) for i in range(n)]

    def sector(a0, a1, r0, r1, n=8):
        out = [pol(a0 + (a1 - a0) * i / n, r1) for i in range(n + 1)]
        out += [pol(a1 + (a0 - a1) * i / n, r0) for i in range(n + 1)]
        return out

    def arc(a0, a1, r, n=90):
        return [pol(a0 + (a1 - a0) * i / n, r) for i in range(n + 1)]

    # visible: bezel ring, black lens mask, display active area, lit windows
    c.poly(circle(R_TUBE_OUT), '#8a8a8a', '#333', 1)
    c.poly(circle(R_BEZEL_IN), '#0b0b0b', '#333', 1)
    c.poly(circle(R_ACTIVE), '#1d2a44', '#000', 0.6)
    r_mid = (R_WIN_IN + R_WIN_OUT) / 2
    half = math.degrees(1.0 / r_mid)          # windows 2.0 mm wide at mid radius
    for i, a in enumerate(rpm_angles()):
        c.poly(sector(a - half, a + half, R_WIN_IN, R_WIN_OUT), ramp(i), 'none')
    for a, col in INDICATORS:
        c.poly(sector(a - half * 1.3, a + half * 1.3, R_WIN_IN, R_WIN_OUT), col, 'none')
    sx, sy = pol(SENSOR_ANG, r_mid)
    c.poly([(sx + 5 * math.cos(k * math.pi / 8), sy + 5 * math.sin(k * math.pi / 8)) for k in range(16)], '#555', '#999', 0.8)

    # hidden (dashed): display glass, clear ring fingers and web, LEDs, main board, tube inside, chin + FPC
    c.line(circle(R_GLASS) + [circle(R_GLASS)[0]], '#7ab', 1, True)
    c.line(circle(R_TUBE_IN) + [circle(R_TUBE_IN)[0]], '#bbb', 1, True)
    c.line(circle(R_BOARD) + [circle(R_BOARD)[0]], '#3a3', 1, True)
    for r in (R_FIN_IN, R_RING_OUT):
        c.line(arc(-RING_END, RING_END, r), '#0af', 1.2, True)
    for a in (-RING_END, RING_END):
        c.line([pol(a, R_FIN_IN), pol(a, R_RING_OUT)], '#0af', 1.2, True)
    fingers = rpm_angles() + [a for a, _ in INDICATORS]
    for a in fingers:   # finger slots: halfway to the neighbour, 0.6 wide
        for side in (-1, 1):
            da = math.degrees((3.4 / 2) / R_LED) * side
            c.line([pol(a + da, R_FIN_IN), pol(a + da, R_FIN_OUT if LIP else R_RING_OUT)], '#0af', 0.8)
    for a in fingers:
        t = math.radians(a)
        cx, cy = R_LED * math.sin(t), R_LED * math.cos(t)
        u = (math.sin(t), math.cos(t)); v = (math.cos(t), -math.sin(t))   # radial, tangential
        pts = []
        for du, dv in ((-0.7, -LED_W / 2), (0.7, -LED_W / 2), (0.7, LED_W / 2), (-0.7, LED_W / 2), (-0.7, -LED_W / 2)):
            pts.append(F(cx + u[0] * du + v[0] * dv, cy + u[1] * du + v[1] * dv))
        c.line(pts, '#e33', 0.9)
    y_top = math.sqrt(R_GLASS ** 2 - CHIN_HALF_W ** 2)
    chin = [F(-CHIN_HALF_W, -y_top), F(-CHIN_HALF_W, -CHIN_BOTTOM), F(CHIN_HALF_W, -CHIN_BOTTOM), F(CHIN_HALF_W, -y_top)]
    c.line(chin, '#d00', 1.4, True)
    c.line([F(-FPC_HALF_W, -CHIN_BOTTOM), F(-FPC_HALF_W, -CHIN_BOTTOM - 2.5), F(FPC_HALF_W, -CHIN_BOTTOM - 2.5),
            F(FPC_HALF_W, -CHIN_BOTTOM)], '#d00', 1, True)
    r_corner = math.hypot(CHIN_HALF_W, CHIN_BOTTOM)

    # labels
    xl = CX + 46 * S + 30
    rows = [
        (pol(30, (R_BEZEL_IN + R_TUBE_OUT) / 2), f'bezel ring r {R_BEZEL_IN:g}-{R_TUBE_OUT:g} ({BEZEL_W:.2f} wide), flush with the tube Ø{2 * R_TUBE_OUT:g}', '#333'),
        (pol(10, (R_ACTIVE + R_WIN_IN) / 2 + (0.1 if LIP else -0.5)), 'lens mask (black) over the ring lip and dead border' if LIP else 'lens mask (black) over the dead border and finger inner walls', '#333'),
        (pol(60, r_mid), f'{N_RPM} RPM windows r {R_WIN_IN:g}-{R_WIN_OUT:g}, ±{RPM_SPAN:g}°, 2.0 wide', '#333'),
        (pol(134, r_mid), '6 indicator windows ±134 / 143 / 152° (symbols cut in the mask)', '#333'),
        (pol(SENSOR_ANG, r_mid), f'light sensor window {SENSOR_ANG:g}° (own finger or a plain hole)', '#333'),
        (pol(75, R_LED), f'hidden: LEDs at r {R_LED:g} on the main board rear (red)', '#e33'),
        (pol(95, R_RING_OUT), (f'hidden: clear C-ring r {R_FIN_IN:g}-{R_RING_OUT:g}, ends ±{RING_END:g}°, finger slots (blue)' if LIP else
                                 f'hidden: clear comb r {R_FIN_IN:g}-{R_RING_OUT:g}, ends ±{RING_END:g}°, slots to the edge (blue)'), '#08c'),
        (pol(110, R_GLASS), f'hidden: display glass r {R_GLASS:g} (dashed)', '#579'),
        (F(CHIN_HALF_W, -CHIN_BOTTOM), f'display chin + FPC, ASSUMED rectangle: corners at r {r_corner:.1f} > tube ID r {R_TUBE_IN:g}', '#d00'),
    ]
    for side in (1, -1):
        sel = sorted([r for r in rows if (r[0][0] - CX) * side >= 0], key=lambda t: t[0][1])
        xl = CX + side * (46 * S + 40)
        ys = spread([py for (px, py), s, col in sel], 34, CY - 46 * S)
        for ((px, py), s, col), y in zip(sel, ys):
            c.line([(px, py), (xl - side * 6, y - 4)], '#999')
            c.text(xl, y, s, 11, 'start' if side > 0 else 'end', col)
    c.text(CX, CY + 46 * S + 36, 'Check the chin outline on the DLC drawing before going further', 11, 'middle', '#d00')
    c.text(60, c.h - 40, f'Clear light-guide ring variant ({VARIANT}), front view (as the rider sees it), 1:1 = {S:g} px/mm. Concept, not decided (2026-12-11).', 11)
    c.text(60, c.h - 22, 'Solid = visible. Dashed/thin = hidden behind the mask or bezel.', 11)
    return c


here = os.path.dirname(os.path.abspath(__file__))
for v in VARIANTS:          # first pass: numbers for the comparison line
    use(v)
for v, suffix in (('lip', ''), ('straight', '_v2')):
    use(v)
    for name, cv in (('stack_clearring' + suffix + '_section', section()), ('stack_clearring' + suffix + '_front', front())):
        open(os.path.join(here, name + '.svg'), 'w', encoding='utf-8', newline='\n').write(cv.svg())
        if len(sys.argv) > 1:
            cv.png(os.path.join(sys.argv[1], name + '.png'))
    print(f'{v:9} tube {TUBE_LEN:.1f}  overall {OVERALL:.1f}  bezel {BEZEL_W:.2f}  display->lens {GAP_LENS:.2f}  '
          f'ring top {Z_TOP:.2f}  window r {R_WIN_IN:g}-{R_WIN_OUT:g}')
