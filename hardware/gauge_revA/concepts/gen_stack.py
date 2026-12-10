"""Gauge stack cross-section (half section, centre line on the left, tube wall on the right).

    py -3 gen_stack.py [preview.png]

Writes stack_revA.svg next to this script; with a PNG path also writes a raster preview (needs Pillow).
z = 0 is the main board's front face; + is towards the rider. Numbers: see README "Stack".
"""
import os
import sys

# ------------------------------------------------------------------------------------------ dimensions (mm)
T_MAIN = 1.6          # main board
T_RING = 1.6          # ring board
STACK_J8 = 6.48       # Samtec TMM + SMM mated (board to board), samtec.com/products/smm
T_DISP = 3.96         # DLC-T2.8CHR#1 module
R_GLASS = 37.07
R_ACTIVE = 35.07      # display active area (2.00 dead border)
R_CELL_IN = 38.65     # LED cell inner edge: barrier inner wall r 37.6-38.65 (>= 1 mm, opaque)
R_CELL_OUT = 40.5     # LED cell outer edge at the ring board (cells taper outward towards the lens)
R_RING_IN, R_RING_OUT = 37.6, 42.0
R_LED, LED_W, LED_H = 39.3, 1.55, 0.65
R_J8 = 39.8
R_BOARD = 42.0        # main board radius (84 mm board; README "Board target" said ~82)
R_TUBE_IN, R_TUBE_OUT = 42.8, 44.45
T_BARRIER = 2.0       # black light barrier: ring board -> lens distance, lets each LED fill its cell
GAP_LENS = 0.5        # display glass -> lens back (air gap; never touching: Newton rings, pressure marks)
T_LENS, T_GASKET, T_BEZEL = 2.5, 1.0, 2.5
R_BEZEL_IN = 41.0     # bezel ring and gasket stay outside the LED band (LED edge r 40.05)
R_LOC = 42.6          # lens and light barrier OD: just under the tube ID, they centre the front unit
REAR_PARTS = 2.5      # tallest rear parts (FH12 2.0, LPS4018 1.8) + margin
GAP_BACK = 12.0       # main board rear face -> back plate inner face (gland nut, wire bends, FPC fold)
T_PLATE = 1.5         # each back plate layer

# derived
Z_RING_B = STACK_J8
Z_RING_F = Z_RING_B + T_RING
SPACER = Z_RING_F + T_BARRIER - GAP_LENS - T_DISP   # carrier pocket floor under the display
Z_DISP_B, Z_DISP_F = SPACER, SPACER + T_DISP
Z_BAR = Z_RING_F + T_BARRIER
Z_LENS_F = Z_BAR + T_LENS
Z_RIM = Z_LENS_F                    # tube front rim flush with the lens front
Z_MAIN_R = -T_MAIN
Z_PLATE_IN = Z_MAIN_R - GAP_BACK
Z_TUBE_B = Z_PLATE_IN - T_PLATE     # tube back rim
Z_BACK = Z_TUBE_B - T_PLATE
Z_FRONT = Z_RIM + T_GASKET + T_BEZEL
TUBE_LEN = Z_RIM - Z_TUBE_B

# ------------------------------------------------------------------------------------------ drawing
S = 19.0                       # px per mm
X0, Y0 = 120, 40               # left margin, top margin
W = int(X0 + 46 * S + 420)
H = int(Y0 + (Z_FRONT - Z_BACK) * S + 60)


def X(r):
    return X0 + r * S


def Y(z):
    return Y0 + (Z_FRONT - z) * S


items = []  # ('rect', r0, z0, r1, z1, fill, label) / ('line', ...) / ('text', ...)


def rect(r0, z0, r1, z1, fill, stroke='#333'):
    items.append(('rect', X(r0), Y(max(z0, z1)), X(r1), Y(min(z0, z1)), fill, stroke))


def text(x, y, s, size=11, anchor='start', color='#111'):
    items.append(('text', x, y, s, size, anchor, color))


def line(x0, y0, x1, y1, color='#888', dash=False):
    items.append(('line', x0, y0, x1, y1, color, dash))


def callout(r, z, s, dy=0):
    """Leader from a point to a label column on the right (dy: move the label up/down in px)."""
    xl = X(46) + 12
    line(X(r), Y(z), xl - 16, Y(z))
    line(xl - 16, Y(z), xl - 4, Y(z) + dy)
    text(xl, Y(z) + dy + 4, s)


# front: bezel ring + gasket on the tube rim (outside the LED band), lens inside the tube on the light barrier
rect(R_BEZEL_IN, Z_RIM + T_GASKET, R_TUBE_OUT, Z_FRONT, '#777'); callout(44, Z_RIM + T_GASKET + T_BEZEL / 2, f'bezel ring {T_BEZEL:g} (opening r {R_BEZEL_IN:g})')
rect(R_BEZEL_IN, Z_RIM, R_TUBE_OUT, Z_RIM + T_GASKET, '#444'); callout(43.5, Z_RIM + T_GASKET / 2, f'gasket / VHB {T_GASKET:g}: bezel to lens edge and tube rim')
rect(0, Z_BAR, R_LOC, Z_LENS_F, '#cde8f5'); callout(20, Z_BAR + T_LENS / 2, f'lens {T_LENS:g}, OD just under tube ID (centres the front)', -6)
rect(R_ACTIVE, Z_BAR, R_CELL_IN, Z_BAR + 0.2, '#000'); rect(R_CELL_OUT, Z_BAR, R_LOC, Z_BAR + 0.2, '#000')
rect(R_CELL_IN, Z_BAR, R_CELL_OUT, Z_BAR + 0.2, '#f4f4ff')
callout(36.5, Z_BAR + 0.1, 'lens back: black mask; display window to r 35.07; frosted window per LED', -9)
rect(R_RING_IN, Z_RING_F, R_CELL_IN, Z_BAR, '#222'); rect(R_CELL_OUT, Z_RING_F, R_LOC, Z_BAR, '#222')
rect(R_RING_IN, Z_BAR - 0.3, R_CELL_IN, Z_BAR, '#000', '#000')
callout(38.1, Z_BAR - 0.15, 'black foam/VHB seal on the barrier inner wall', 3)
callout(41.5, Z_RING_F + 0.9, f'light barrier {T_BARRIER:g}, printed; inner wall r 37.6-38.65; gap to display {GAP_LENS:g}', 12)
rect(R_LED - LED_W / 2, Z_RING_F, R_LED + LED_W / 2, Z_RING_F + LED_H, '#e33')
rect(R_RING_IN, Z_RING_B, R_RING_OUT, Z_RING_F, '#1c1c1c'); callout(R_RING_OUT, (Z_RING_B + Z_RING_F) / 2 - 0.2, f'ring board {T_RING:g}, black solder mask (LEDs 0.65 on front)')
rect(R_J8 - 1.0, 0, R_J8 + 1.0, Z_RING_B, '#d9a441', '#a60'); callout(R_J8 + 1, 1.0, f'J8/J1 Samtec SMM + TMM, mated {STACK_J8:g} (clearance in the carrier)')
rect(0, Z_DISP_B, R_GLASS, Z_DISP_F, '#334'); text(X(12), Y((Z_DISP_B + Z_DISP_F) / 2) + 4, f'display {T_DISP:g}', color='#fff')
rect(R_RING_IN, SPACER, R_RING_OUT, Z_RING_B, '#777', '#777'); callout(R_RING_OUT, (SPACER + Z_RING_B) / 2, f'carrier ledge at {Z_RING_B:g} (under the ring board)')
rect(0, 0, R_RING_OUT, SPACER, '#777', '#777'); callout(R_RING_OUT, 3.4, f'printed carrier (black ASA), display floor at {SPACER:.2f}')
rect(R_J8 - 1.0, 0, R_J8 + 1.0, Z_RING_B, '#d9a441', '#a60')

# main board and behind it
rect(0, Z_MAIN_R, R_BOARD, 0, '#2a7d2a'); callout(R_BOARD, -T_MAIN / 2, f'main board {T_MAIN:g}, Ø{2 * R_BOARD:g}')
for r0, w in ((6, 5), (16, 4), (31, 5.5)):
    rect(r0, Z_MAIN_R - REAR_PARTS, r0 + w, Z_MAIN_R, '#555')
callout(36.5, Z_MAIN_R - REAR_PARTS / 2, f'rear parts ≤ {REAR_PARTS:g} (FPC conn., inductor)')
rect(24, Z_PLATE_IN, 25.5, Z_MAIN_R, '#c8b273'); callout(25.5, Z_PLATE_IN + 4, f'standoff {GAP_BACK:g} (back plate → main board)')
rect(10, Z_PLATE_IN, 18, Z_PLATE_IN + 5.5, '#888'); text(X(10.3), Y(Z_PLATE_IN + 2.5), 'gland nut', 10, color='#fff')
rect(0, Z_TUBE_B, 42.7, Z_PLATE_IN, '#9aa'); callout(42, (Z_TUBE_B + Z_PLATE_IN) / 2, f'back plate inner disc {T_PLATE:g}')
rect(0, Z_BACK, R_TUBE_OUT, Z_TUBE_B, '#9aa'); callout(44, (Z_BACK + Z_TUBE_B) / 2, f'back plate outer disc {T_PLATE:g}')

# tube wall
rect(R_TUBE_IN, Z_TUBE_B, R_TUBE_OUT, Z_RIM, '#444')

# axis and dimensions
line(X(0), Y(Z_FRONT) - 10, X(0), Y(Z_BACK) + 10, '#c00', True)
text(X(0) + 4, Y(Z_FRONT) - 14, 'centre line', 10, color='#c00')
xd = X(0) - 40
for z0, z1, s in ((Z_TUBE_B, Z_RIM, f'tube {TUBE_LEN:.1f}'), (Z_BACK, Z_FRONT, f'overall {Z_FRONT - Z_BACK:.1f}')):
    line(xd, Y(z0), xd, Y(z1), '#06c')
    line(xd - 4, Y(z0), xd + 4, Y(z0), '#06c'); line(xd - 4, Y(z1), xd + 4, Y(z1), '#06c')
    items.append(('vtext', xd - 6, (Y(z0) + Y(z1)) / 2, s))
    xd += 22
text(X(0), H - 18, 'Gauge stack, half section (front at top). z = 0 is the main board front. mm. Rev A draft 2026-12-10 (v5).', 11)


def svg():
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" '
           f'font-family="Segoe UI, Arial, sans-serif"><rect width="{W}" height="{H}" fill="#fff"/>']
    for it in items:
        if it[0] == 'rect':
            _, x0, y0, x1, y1, f, s = it
            out.append(f'<rect x="{x0:.1f}" y="{y0:.1f}" width="{x1 - x0:.1f}" height="{y1 - y0:.1f}" fill="{f}" '
                       f'stroke="{s}" stroke-width="0.6"/>')
        elif it[0] == 'line':
            _, x0, y0, x1, y1, c, d = it
            out.append(f'<line x1="{x0:.1f}" y1="{y0:.1f}" x2="{x1:.1f}" y2="{y1:.1f}" stroke="{c}" stroke-width="1"'
                       + (' stroke-dasharray="6 4"' if d else '') + '/>')
        elif it[0] == 'text':
            _, x, y, s, size, a, c = it
            out.append(f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size}" text-anchor="{a}" fill="{c}">{s}</text>')
        elif it[0] == 'vtext':
            _, x, y, s = it
            out.append(f'<text x="{x:.1f}" y="{y:.1f}" font-size="11" text-anchor="middle" fill="#06c" '
                       f'transform="rotate(-90 {x:.1f} {y:.1f})">{s}</text>')
    out.append('</svg>')
    return '\n'.join(out)


def png(path):
    from PIL import Image, ImageDraw, ImageFont
    im = Image.new('RGB', (W, H), 'white')
    d = ImageDraw.Draw(im)
    try:
        font = ImageFont.truetype('arial.ttf', 12)
    except OSError:
        font = ImageFont.load_default()
    for it in items:
        if it[0] == 'rect':
            _, x0, y0, x1, y1, f, s = it
            d.rectangle([x0, y0, x1, y1], fill=f, outline=s)
        elif it[0] == 'line':
            _, x0, y0, x1, y1, c, _d = it
            d.line([x0, y0, x1, y1], fill=c)
        elif it[0] == 'text':
            _, x, y, s, size, a, c = it
            w = d.textlength(s, font=font)
            d.text((x - (w / 2 if a == 'middle' else 0), y - 11), s, fill=c, font=font)
        elif it[0] == 'vtext':
            _, x, y, s = it
            tw = d.textlength(s, font=font)
            lay = Image.new('RGBA', (int(tw) + 4, 16), (255, 255, 255, 0))
            ImageDraw.Draw(lay).text((2, 0), s, fill='#06c', font=font)
            lay = lay.rotate(90, expand=True)
            im.paste(lay, (int(x - 14), int(y - lay.size[1] / 2)), lay)
    im.save(path)


here = os.path.dirname(os.path.abspath(__file__))
open(os.path.join(here, 'stack_revA.svg'), 'w', encoding='utf-8', newline='\n').write(svg())
if len(sys.argv) > 1:
    png(sys.argv[1])
print(f'spacer {SPACER:.2f}  ring front {Z_RING_F:.2f}  tube rim {Z_RIM:.2f}  tube length {TUBE_LEN:.1f}  '
      f'overall {Z_FRONT - Z_BACK:.1f}')
