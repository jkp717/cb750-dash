"""Generate gauge-face concept renders (SVG) at true scale: 5 px = 1 mm.

Geometry (mm): housing OD 94, bezel opening ~82, display glass 74.13, active area 70.13.
LED ring sits in the visible gap between the glass edge and the bezel opening (r 37.1..41 mm).
The bottom ~120 deg has no LEDs: the panel's FPC "chin" occupies that area.
"""
import math
import sys
from pathlib import Path

S = 5.0                     # px per mm
W, H = 560, 660
CX, CY = W / 2, 290
R_OD = 47 * S               # housing outside
R_BEZ_IN = 41 * S           # bezel opening
R_GLASS = 74.13 / 2 * S
R_ACTIVE = 70.13 / 2 * S
R_LED = 39.1 * S
LED_R = 1.6 * S             # 3.2 mm lens

OUT = Path(sys.argv[1])


def pol(r, deg):
    """Polar -> xy; deg clockwise from 12 o'clock."""
    a = math.radians(deg)
    return CX + r * math.sin(a), CY - r * math.cos(a)


def arc(r, a0, a1):
    x0, y0 = pol(r, a0)
    x1, y1 = pol(r, a1)
    large = 1 if (a1 - a0) % 360 > 180 else 0
    return f"M{x0:.1f},{y0:.1f} A{r:.1f},{r:.1f} 0 {large} 1 {x1:.1f},{y1:.1f}"


DEFS = f"""
<defs>
  <radialGradient id="bezel" cx="50%" cy="35%" r="70%">
    <stop offset="0" stop-color="#9aa0a6"/><stop offset="0.55" stop-color="#4b5056"/><stop offset="1" stop-color="#1d2024"/>
  </radialGradient>
  <linearGradient id="bezelEdge" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0" stop-color="#d9dde1"/><stop offset="1" stop-color="#2a2d31"/>
  </linearGradient>
  <radialGradient id="screenDark" cx="50%" cy="40%" r="65%">
    <stop offset="0" stop-color="#1a1d22"/><stop offset="1" stop-color="#050607"/>
  </radialGradient>
  <radialGradient id="screenNight" cx="50%" cy="45%" r="65%">
    <stop offset="0" stop-color="#140a04"/><stop offset="1" stop-color="#030201"/>
  </radialGradient>
  <linearGradient id="glare" x1="0" y1="0" x2="1" y2="1">
    <stop offset="0" stop-color="#ffffff" stop-opacity="0.10"/><stop offset="0.45" stop-color="#ffffff" stop-opacity="0.02"/>
    <stop offset="1" stop-color="#ffffff" stop-opacity="0"/>
  </linearGradient>
  <filter id="glow" x="-200%" y="-200%" width="500%" height="500%">
    <feGaussianBlur stdDeviation="5" result="b"/><feMerge><feMergeNode in="b"/><feMergeNode in="SourceGraphic"/></feMerge>
  </filter>
  <filter id="softglow" x="-50%" y="-50%" width="200%" height="200%">
    <feGaussianBlur stdDeviation="2.5" result="b"/><feMerge><feMergeNode in="b"/><feMergeNode in="SourceGraphic"/></feMerge>
  </filter>
  <clipPath id="active"><circle cx="{CX}" cy="{CY}" r="{R_ACTIVE}"/></clipPath>
</defs>"""


def housing(screen_fill="url(#screenDark)"):
    return f"""
<circle cx="{CX}" cy="{CY}" r="{R_OD}" fill="url(#bezel)"/>
<circle cx="{CX}" cy="{CY}" r="{R_OD - 1.5}" fill="none" stroke="url(#bezelEdge)" stroke-width="3"/>
<circle cx="{CX}" cy="{CY}" r="{R_BEZ_IN + 2}" fill="none" stroke="#15171a" stroke-width="4"/>
<circle cx="{CX}" cy="{CY}" r="{R_BEZ_IN}" fill="#0b0c0d"/>
<circle cx="{CX}" cy="{CY}" r="{R_GLASS}" fill="#000"/>
<circle cx="{CX}" cy="{CY}" r="{R_ACTIVE}" fill="{screen_fill}"/>"""


def glass_overlay():
    return f"""
<circle cx="{CX}" cy="{CY}" r="{R_BEZ_IN}" fill="url(#glare)" pointer-events="none"/>"""


def led(deg, color, lit, dim=1.0):
    x, y = pol(R_LED, deg)
    if lit:
        return (f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{LED_R}" fill="{color}" opacity="{dim}" filter="url(#glow)"/>'
                f'<circle cx="{x - 1.5:.1f}" cy="{y - 1.5:.1f}" r="{LED_R * 0.35}" fill="#fff" opacity="{0.7 * dim}"/>')
    return (f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{LED_R}" fill="{color}" opacity="0.16"/>'
            f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{LED_R}" fill="none" stroke="#2c2f33" stroke-width="1"/>'
            f'<circle cx="{x - 1.5:.1f}" cy="{y - 1.5:.1f}" r="{LED_R * 0.3}" fill="#fff" opacity="0.12"/>')


def bezel_label(deg, text, size=11, color="#e8eaed", r=None):
    r = r or (R_BEZ_IN + R_OD) / 2
    x, y = pol(r, deg)
    return (f'<text x="{x:.1f}" y="{y:.1f}" fill="{color}" font-family="Arial Narrow, Arial, sans-serif" '
            f'font-weight="bold" font-size="{size}" text-anchor="middle" dominant-baseline="central" '
            f'opacity="0.85">{text}</text>')


# Discrete warning LEDs: (angle, label, colour)
WARN = [
    (-100, "OIL", "#ff2a1f"),
    (-76, "TEMP", "#ffb000"),
    (-50, "◀", "#2bff6a"),
    (-22, "N", "#2bff6a"),
    (22, "HI", "#2f7bff"),
    (50, "▶", "#2bff6a"),
    (76, "BATT", "#ffb000"),
    (100, "☎", "#e8f0ff"),
]


def warn_ring(lit, dim=1.0):
    out = []
    for deg, lab, col in WARN:
        out.append(led(deg, col, lab in lit, dim))
        out.append(bezel_label(deg, lab, 12 if len(lab) <= 2 else 10))
    return "\n".join(out)


def txt(x, y, s, size, color="#fff", weight="normal", anchor="middle", family="Arial, sans-serif",
        spacing=0, opacity=1.0, extra=""):
    return (f'<text x="{x:.1f}" y="{y:.1f}" fill="{color}" font-family="{family}" font-weight="{weight}" '
            f'font-size="{size}" text-anchor="{anchor}" letter-spacing="{spacing}" opacity="{opacity}" '
            f'dominant-baseline="central" {extra}>{s}</text>')


def caption(title, lines):
    y0 = CY + R_OD + 30
    out = [txt(CX, y0, title, 20, "#111", "bold")]
    for i, l in enumerate(lines):
        out.append(txt(CX, y0 + 26 + i * 19, l, 13.5, "#444"))
    return "\n".join(out)


def svg(body):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">'
            f'<rect width="{W}" height="{H}" fill="#f4f4f2"/>{DEFS}{body}</svg>')


# ---------------------------------------------------------------- 1. Classic
def face_classic():
    b = [housing()]
    g = ['<g clip-path="url(#active)">']
    a0, a1, vmax = -135, 135, 140
    ang = lambda v: a0 + (a1 - a0) * v / vmax
    # rpm inner arc
    rpm, rmax = 4300, 10000
    ra = lambda v: -120 + 240 * v / rmax
    g.append(f'<path d="{arc(104, -120, 120)}" stroke="#2a2e33" stroke-width="7" fill="none" stroke-linecap="round"/>')
    g.append(f'<path d="{arc(104, ra(8500), 120)}" stroke="#7a1d18" stroke-width="7" fill="none"/>')
    g.append(f'<path d="{arc(104, -120, ra(rpm))}" stroke="#f0f0f0" stroke-width="7" fill="none" stroke-linecap="round"/>')
    for k in range(0, 11):
        x, y = pol(90, ra(k * 1000))
        g.append(txt(x, y, k, 9.5, "#8b9096"))
    for v in range(0, vmax + 1, 5):
        a = ang(v)
        major = v % 20 == 0
        mid = v % 10 == 0
        r0 = R_ACTIVE - 4
        r1 = r0 - (18 if major else 11 if mid else 7)
        x0, y0 = pol(r0, a)
        x1, y1 = pol(r1, a)
        col = "#ff6a1a" if v > 120 else "#f2f2f2"
        g.append(f'<line x1="{x0:.1f}" y1="{y0:.1f}" x2="{x1:.1f}" y2="{y1:.1f}" stroke="{col}" '
                 f'stroke-width="{3 if major else 1.6}"/>')
        if major:
            x, y = pol(r0 - 36, a)
            g.append(txt(x, y, v, 21, col, "bold", family="Arial Narrow, Arial, sans-serif"))
    # readouts
    g.append(txt(CX, CY - 48, "10:42", 20, "#f2f2f2", "bold", spacing=1))
    g.append(txt(CX, CY + 52, "48", 34, "#fff", "bold", family="Consolas, monospace"))
    g.append(txt(CX, CY + 76, "MPH", 11, "#8b9096", spacing=2))
    g.append(txt(CX, CY + 108, "ODO 12,483.7", 13, "#c9cdd1", family="Consolas, monospace"))
    g.append(txt(CX, CY + 127, "TRIP A 128.4", 13, "#c9cdd1", family="Consolas, monospace"))
    g.append(txt(CX - 48, CY + 146, "OIL 96°C", 11.5, "#8b9096"))
    g.append(txt(CX + 48, CY + 146, "14.2 V", 11.5, "#8b9096"))
    # needle
    a = ang(48)
    xt, yt = pol(R_ACTIVE - 10, a)
    xb, yb = pol(-22, a)
    g.append(f'<line x1="{xb:.1f}" y1="{yb:.1f}" x2="{xt:.1f}" y2="{yt:.1f}" stroke="#ff5a14" stroke-width="5" '
             f'stroke-linecap="round" filter="url(#softglow)"/>')
    g.append(f'<circle cx="{CX}" cy="{CY}" r="13" fill="#2b2e33" stroke="#555" stroke-width="2"/>')
    g.append("</g>")
    b += g
    b.append(warn_ring({"◀", "HI"}))
    b.append(glass_overlay())
    b.append(caption("1 · Classic",
                     ["Drawn needle speedo 0–140 mph, inner RPM arc, odo/trip, clock.",
                      "8 discrete warning LEDs in the ring; labels engraved on the bezel.",
                      "Shown: left turn + high beam lit."]))
    return svg("\n".join(b))


# ---------------------------------------------------------------- 2. Minimal
def face_minimal():
    b = [housing()]
    g = ['<g clip-path="url(#active)">']
    rpm, rmax = 3800, 10000
    ra = lambda v: -135 + 270 * v / rmax
    rr = R_ACTIVE - 12
    g.append(f'<path d="{arc(rr, -135, 135)}" stroke="#202328" stroke-width="10" fill="none" stroke-linecap="round"/>')
    g.append(f'<path d="{arc(rr, ra(8500), 135)}" stroke="#5a1512" stroke-width="10" fill="none" stroke-linecap="round"/>')
    g.append(f'<path d="{arc(rr, -135, ra(rpm))}" stroke="#35d0ff" stroke-width="10" fill="none" '
             f'stroke-linecap="round" filter="url(#softglow)"/>')
    g.append(txt(CX, CY - 92, "9:15", 20, "#cfd3d7", spacing=1))
    g.append(txt(CX, CY - 5, "47", 118, "#ffffff", "bold", family="Arial Narrow, Arial, sans-serif", spacing=-3))
    g.append(txt(CX, CY + 62, "MPH", 13, "#7d838a", spacing=4))
    g.append(txt(CX, CY + 100, "3,800 rpm", 14, "#35d0ff"))
    g.append(txt(CX, CY + 128, "TRIP A  128.4 mi", 12.5, "#9aa0a6", family="Consolas, monospace"))
    g.append("</g>")
    b += g
    b.append(warn_ring(set()))
    b.append(glass_overlay())
    b.append(caption("2 · Minimal",
                     ["Large digital speed, RPM as a thin arc (red zone 8,500+), clock, trip.",
                      "Same 8-LED warning ring; all off while riding normally.",
                      "Shown: cruising, no warnings."]))
    return svg("\n".join(b))


# ---------------------------------------------------------------- 3. LED tach ring
def face_tachring():
    b = [housing()]
    n, a0, a1 = 27, -130, 130
    rpm, rmax = 7600, 10000
    lit_n = round(n * rpm / rmax)
    leds = []
    for i in range(n):
        a = a0 + (a1 - a0) * i / (n - 1)
        frac = i / (n - 1)
        col = "#2bff6a" if frac < 0.6 else "#ffb000" if frac < 0.82 else "#ff2a1f"
        leds.append(led(a, col, i < lit_n))
    b += leds
    for k in range(0, 11, 2):
        a = a0 + (a1 - a0) * k / 10
        b.append(bezel_label(a, k, 12))
    b.append(bezel_label(180, "x1000 RPM", 9, "#c9cdd1"))
    g = ['<g clip-path="url(#active)">']
    g.append(txt(CX, CY - 100, "7,600", 30, "#ffb000", "bold", family="Consolas, monospace"))
    g.append(txt(CX, CY - 76, "RPM", 10, "#8b9096", spacing=3))
    g.append(txt(CX, CY + 8, "83", 104, "#fff", "bold", family="Arial Narrow, Arial, sans-serif", spacing=-3))
    g.append(txt(CX, CY + 66, "MPH", 12, "#7d838a", spacing=4))
    # telltales on screen
    g.append(txt(CX - 46, CY + 100, "◀", 22, "#2bff6a", extra='filter="url(#softglow)"'))
    g.append(txt(CX, CY + 100, "N", 20, "#1f3a26", "bold"))
    g.append(txt(CX + 46, CY + 100, "▶", 22, "#1c3324"))
    g.append(txt(CX, CY + 132, "0–60  4.9 s", 13, "#c9cdd1", family="Consolas, monospace"))
    g.append("</g>")
    b += g
    b.append(glass_overlay())
    b.append(caption("3 · Performance: LED tach ring",
                     ["27 LEDs as an RPM bar (green / amber / red), RPM scale on the bezel.",
                      "Warnings and turn arrows move onto the screen.",
                      "Shown: 7,600 rpm, left turn on, 0–60 timer."]))
    return svg("\n".join(b))


# ---------------------------------------------------------------- 4. Night + phone alert
def face_night():
    b = [housing("url(#screenNight)")]
    g = ['<g clip-path="url(#active)">']
    amber = "#ff9a2e"
    rpm, rmax = 2900, 10000
    ra = lambda v: -135 + 270 * v / rmax
    rr = R_ACTIVE - 12
    g.append(f'<path d="{arc(rr, -135, 135)}" stroke="#1d1007" stroke-width="7" fill="none" stroke-linecap="round"/>')
    g.append(f'<path d="{arc(rr, -135, ra(rpm))}" stroke="{amber}" stroke-width="7" fill="none" '
             f'stroke-linecap="round" opacity="0.8"/>')
    g.append(txt(CX, CY - 100, "11:58", 18, amber, opacity=0.8, spacing=1))
    g.append(txt(CX, CY - 48, "34", 72, amber, "bold", family="Arial Narrow, Arial, sans-serif", opacity=0.92))
    g.append(txt(CX, CY - 8, "MPH", 11, "#8a5a2c", spacing=4))
    # phone alert card
    g.append(f'<rect x="{CX - 118}" y="{CY + 18}" width="236" height="92" rx="16" fill="#1e1209" '
             f'stroke="{amber}" stroke-opacity="0.55" stroke-width="1.5"/>')
    g.append(txt(CX, CY + 40, "☎  INCOMING CALL", 12.5, "#d9a066", "bold", spacing=2))
    g.append(txt(CX, CY + 68, "Alex Rivera", 24, "#ffd2a0", "bold"))
    g.append(txt(CX, CY + 95, "hold B to decline", 11, "#8a5a2c"))
    g.append(txt(CX, CY + 135, "OIL 88°C   13.9 V", 12, "#8a5a2c", family="Consolas, monospace"))
    g.append("</g>")
    b += g
    b.append(warn_ring({"HI", "☎"}, dim=0.55))
    b.append(glass_overlay())
    b.append(caption("4 · Night + phone alert",
                     ["Amber palette, dimmed backlight and LEDs (ambient light sensor).",
                      "Call alert from the iPhone (ANCS) over the speed readout.",
                      "Shown: high beam + phone LED lit, dimmed."]))
    return svg("\n".join(b))


# ---------------------------------------------------------------- 5. Dense tach ring + separate warning LEDs
# RPM bar: N addressable 1515 LEDs over -108..+108 deg (shortened from 118 on 2026-12-10 for J8 and the sensor). Warnings: 4 + 4 discrete LEDs in the lower arcs either
# side of the panel chin (chin occupies about +/-23 deg around the bottom).
N_TACH, T0, T1 = 45, -108, 108
TACH_LED_R = 1.0 * S                       # 2.0 mm package
WARN_SPLIT = [
    (-134, "◀", "#2bff6a"), (-143, "N", "#2bff6a"), (-152, "OIL", "#ff2a1f"),
    (134, "▶", "#2bff6a"), (143, "HI", "#2f7bff"), (152, "TEMP", "#ffb000"),
]


def small_led(deg, color, lit, r_px, dim=1.0):
    x, y = pol(R_LED, deg)
    if lit:
        return (f'<rect x="{x - r_px:.1f}" y="{y - r_px:.1f}" width="{2 * r_px}" height="{2 * r_px}" rx="1.5" '
                f'fill="{color}" opacity="{dim}" filter="url(#glow)" transform="rotate({deg} {x:.1f} {y:.1f})"/>')
    return (f'<rect x="{x - r_px:.1f}" y="{y - r_px:.1f}" width="{2 * r_px}" height="{2 * r_px}" rx="1.5" '
            f'fill="#d8d8d0" opacity="0.13" transform="rotate({deg} {x:.1f} {y:.1f})"/>')


def lerp_col(c0, c1, t):
    a = [int(c0[i:i + 2], 16) for i in (1, 3, 5)]
    b = [int(c1[i:i + 2], 16) for i in (1, 3, 5)]
    return "#" + "".join(f"{round(x + (y - x) * t):02x}" for x, y in zip(a, b))


def ramp(frac):
    """Green -> yellow -> red, like the default SimHub rev-light ramp."""
    if frac < 0.6:
        return lerp_col("#20ff50", "#c8ff20", frac / 0.6)
    if frac < 0.85:
        return lerp_col("#ffd000", "#ff7a00", (frac - 0.6) / 0.25)
    return "#ff1e1e"


def tach_angles():
    return [T0 + (T1 - T0) * i / (N_TACH - 1) for i in range(N_TACH)]


def split_warnings(lit):
    out = []
    for deg, lab, col in WARN_SPLIT:
        out.append(led(deg, col, lab in lit))
        out.append(bezel_label(deg, lab, 8.5 if len(lab) > 1 else 10))
    # dividers between the RPM bar and the warning groups
    for d in (-126, 126):
        x0, y0 = pol(R_GLASS + 3, d)
        x1, y1 = pol(R_BEZ_IN - 1, d)
        out.append(f'<line x1="{x0:.1f}" y1="{y0:.1f}" x2="{x1:.1f}" y2="{y1:.1f}" stroke="#3a3e44" stroke-width="2"/>')
    return "\n".join(out)


def rpm_scale(symmetric=False):
    out = []
    if symmetric:            # 0 at both ends, 10 at 12 o'clock
        for k in range(0, 11, 2):
            for side in ((-1, 1) if k < 10 else (1,)):
                a = side * T1 * (1 - k / 10)
                out.append(bezel_label(a, k, 10, "#ff5a4a" if k >= 9 else "#e8eaed"))
        return "\n".join(out)
    for k in range(0, 11):
        a = T0 + (T1 - T0) * k / 10
        out.append(bezel_label(a, k, 10, "#ff5a4a" if k >= 9 else "#e8eaed"))
    return "\n".join(out)


def screen_speed_gear(speed, gear, rpm, extra=None, accent="#ffffff"):
    g = ['<g clip-path="url(#active)">']
    g.append(txt(CX, CY - 112, f"{rpm:,}", 24, accent, "bold", family="Consolas, monospace"))
    g.append(txt(CX, CY - 92, "RPM", 9.5, "#8b9096", spacing=3))
    g.append(txt(CX, CY - 8, gear, 128, "#ffffff", "bold", family="Arial Narrow, Arial, sans-serif"))
    g.append(txt(CX, CY + 58, "GEAR (calc.)", 9.5, "#6c7279", spacing=2))
    g.append(txt(CX, CY + 92, f"{speed}", 34, "#e8eaed", "bold", family="Arial Narrow, Arial, sans-serif"))
    g.append(txt(CX, CY + 114, "MPH", 9.5, "#8b9096", spacing=3))
    if extra:
        g.append(extra)
    g.append("</g>")
    return "\n".join(g)


def face_split(variant):
    b = [housing()]
    angs = tach_angles()
    if variant == "a":       # left-to-right fill
        rpm, gear, speed, lit_w = 6400, "3", 58, {"◀"}
        n_on = round(N_TACH * rpm / 10000)
        for i, a in enumerate(angs):
            b.append(small_led(a, ramp(i / (N_TACH - 1)), i < n_on, TACH_LED_R))
        title = "5a · Dense tach ring: left-to-right fill"
        lines = ["45 addressable 2020 LEDs (3.7 mm pitch) over 236°, green → yellow → red.",
                 "6 separate LEDs low on the ring: turns, neutral, high beam, oil pressure, oil temp.",
                 "Shown: 6,400 rpm, left turn on."]
    elif variant == "b":     # symmetric fill toward the top centre
        rpm, gear, speed, lit_w = 8300, "4", 81, set()
        half = (N_TACH + 1) // 2
        frac = rpm / 10000
        n_side = round(half * frac)
        for i, a in enumerate(angs):
            k = min(i, N_TACH - 1 - i)          # distance from the nearest end
            b.append(small_led(a, ramp(k / (half - 1)), k < n_side, TACH_LED_R))
        title = "5b · Dense tach ring: both sides fill to the top"
        lines = ["Both ends fill toward 12 o'clock and meet at the shift point.",
                 "Big calculated gear (RPM ÷ speed) like a sim-racing dash.",
                 "Shown: 8,300 rpm, no warnings."]
    else:                    # shift flash
        rpm, gear, speed, lit_w = 9400, "2", 52, {"OIL"}
        for a in angs:
            b.append(small_led(a, "#3d7bff", True, TACH_LED_R))
        title = "5c · Shift point: whole bar flashes"
        lines = ["Past the shift RPM the bar flashes (blue here; red/white also work).",
                 "Warning LEDs are a separate circuit, so they stay readable.",
                 "Shown: 9,400 rpm shift flash, oil pressure warning lit."]
    b.append(rpm_scale(symmetric=(variant == "b")))
    b.append(bezel_label(180, "x1000 RPM", 8, "#c9cdd1"))
    b.append(split_warnings(lit_w))
    extra = None
    if variant == "c":
        extra = txt(CX, CY + 140, "SHIFT", 15, "#3d7bff", "bold", spacing=5, extra='filter="url(#softglow)"')
    b.append(screen_speed_gear(speed, gear, rpm, extra, "#3d7bff" if variant == "c" else "#ffb000"))
    b.append(glass_overlay())
    b.append(caption(title, lines))
    return svg("\n".join(b))


faces = {
    "gauge_face_1_classic": face_classic(),
    "gauge_face_2_minimal": face_minimal(),
    "gauge_face_3_led_tach_ring": face_tachring(),
    "gauge_face_4_night_call": face_night(),
}
faces2 = {
    "gauge_face_5a_dense_ring_fill": face_split("a"),
    "gauge_face_5b_dense_ring_symmetric": face_split("b"),
    "gauge_face_5c_dense_ring_shift": face_split("c"),
}
OUT.mkdir(parents=True, exist_ok=True)
for name, s in faces2.items():
    (OUT / f"{name}.svg").write_text(s, encoding="utf-8")
cells2 = "".join(f'<img src="{n}.svg" width="{W}" height="{H}">' for n in faces2)
(OUT / "overview_dense_ring.html").write_text(
    f'<!DOCTYPE html><html><body style="margin:0;background:#f4f4f2;display:grid;'
    f'grid-template-columns:repeat(3,{W}px);gap:0">{cells2}</body></html>', encoding="utf-8")
OUT.mkdir(parents=True, exist_ok=True)
for name, s in faces.items():
    (OUT / f"{name}.svg").write_text(s, encoding="utf-8")

# overview sheet
cells = "".join(f'<img src="{n}.svg" width="{W}" height="{H}">' for n in faces)
(OUT / "overview.html").write_text(
    f'<!DOCTYPE html><html><body style="margin:0;background:#f4f4f2;display:grid;'
    f'grid-template-columns:repeat(2,{W}px);gap:0">{cells}</body></html>', encoding="utf-8")
print("ok")
