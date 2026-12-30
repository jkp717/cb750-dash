"""Label the brain board's probe points on KiCad 3D renders, for CHECKLIST.md step 1.

Render both sides first (from hardware/brain_revA, KiCad 10 kicad-cli; 3200x1800 is what the scale below assumes):
    kicad-cli pcb render --side top    -w 3200 -h 1800 --quality high --background opaque -o <dir>/render_top.png    cb750_brain.kicad_pcb
    kicad-cli pcb render --side bottom -w 3200 -h 1800 --quality high --background opaque -o <dir>/render_bottom.png cb750_brain.kicad_pcb
Then:
    py -3 make_probe_maps.py ../../../hardware/brain_revA/cb750_brain.kicad_pcb <dir>
It writes power_top.jpg, power_bottom.jpg, u4_top.jpg and u4_bottom.jpg next to this script.
Pad positions and nets come from the .kicad_pcb, so the markers follow the board if it changes.
"""
import math
import os
import re
import sys

from PIL import Image, ImageDraw, ImageFont

OUT = os.path.dirname(os.path.abspath(__file__))

# Board outline (mm) and where kicad-cli puts it in a 3200x1800 render (found by detecting the board's edges).
BX0, BY0, BX1, BY1 = 100.0, 100.0, 178.0, 138.3
PX0, PY0, PX1, PY1 = 716, 458, 2448, 1309
SCALE = (PX1 - PX0) / (BX1 - BX0)


def to_px(x, y, side):
    px = PX0 + ((x - BX0) if side == "top" else (BX1 - x)) * SCALE  # bottom view is mirrored left to right
    return px, PY0 + (y - BY0) * SCALE


def blocks(s, key):
    out, i = [], 0
    while True:
        i = s.find("(" + key, i)
        if i < 0:
            return out
        d, j = 0, i
        while True:
            c = s[j]
            if c == "(":
                d += 1
            elif c == ")":
                d -= 1
                if d == 0:
                    break
            elif c == '"':
                j = s.index('"', j + 1)
            j += 1
        out.append(s[i:j + 1])
        i = j + 1


def load_pads(pcb):
    t = open(pcb, encoding="utf8").read()
    pads = {}
    for fp in blocks(t, "footprint "):
        ref = re.search(r'\(property "Reference" "([^"]+)"', fp).group(1)
        at = re.search(r'\n\s*\(at ([-\d.]+) ([-\d.]+)(?: ([-\d.]+))?\)', fp)
        fx, fy, rot = float(at.group(1)), float(at.group(2)), float(at.group(3) or 0)
        layer = re.search(r'\(layer "([^"]+)"\)', fp).group(1)
        th = math.radians(rot)
        for pad in blocks(fp, "pad "):
            m = re.match(r'\(pad "([^"]*)" (\w+)', pad)
            a = re.search(r'\(at ([-\d.]+) ([-\d.]+)', pad)
            x, y = float(a.group(1)), float(a.group(2))
            n = re.search(r'\(net (?:\d+ )?"([^"]*)"\)', pad)
            pads[f"{ref}.{m.group(1)}"] = dict(
                x=fx + x * math.cos(th) + y * math.sin(th),
                y=fy - x * math.sin(th) + y * math.cos(th),
                side="both" if m.group(2) == "thru_hole" else ("top" if layer == "F.Cu" else "bottom"),
                net=(n.group(1) if n else "").split("/")[-1])
    return pads


# U4 module pad -> (pin, net). Same as the table in CHECKLIST.md step 1.
U4 = [(6, "ANT", "RF"), (9, "PA4", "CAN_CS"), (10, "PA8", "TURN_L_N"), (11, "PA1", "RPM"), (12, "PA6", "SPI_MISO"),
      (13, "PA2", "AUX_IO"), (14, "PB8", "HIBEAM_N"), (22, "BOOT0", "BOOT0"), (23, "NRST", "NRST"),
      (25, "PB7", "TURN_R_N"), (26, "PB5", "FLASH_CS"), (27, "PB6", "UART_TX"), (28, "PA3", "OILT_SENSE"),
      (29, "PA7", "SPI_MOSI"), (30, "PA12", "CAN_INT"), (32, "PA11", "OIL_LOW"), (33, "PB4", "FRAM_CS"),
      (34, "PA14", "SWCLK"), (35, "PA13", "SWDIO"), (36, "PA10", "NEUTRAL"), (37, "PA0", "SPEED_N"),
      (38, "PA9", "VIN_SENSE"), (39, "PA5", "SPI_SCK"), (41, "PB0", "STATUS_LED")]


def rank(key):
    ref = key.split(".")[0]
    return {"T": 0, "U": 1, "J": 2}.get(ref[0], 3), key


def u4_labels(pads, side):
    labels = []
    for pad, pin, net in U4:
        if net == "RF":
            cands = ["R11.1"]
        else:
            cands = [k for k, p in pads.items() if p["net"] == net and not k.startswith("U4.")]
        cands = sorted((k for k in cands if pads[k]["side"] in (side, "both")), key=rank)
        if cands:
            k = cands[0]
            name = k.replace(".", " pin ") if k[0] in "UD" else k.replace(".", " pad ")
            if k.startswith("TP"):
                name = k.split(".")[0]
            sub = "U4 pads 6/7 RF" if net == "RF" else f"U4 pad {pad} {net}"
            labels.append((k, name, sub))
    return labels


def power_labels(pads, side):
    want = [("TP1.1", "TP1", "VIN_RP"), ("TP2.1", "TP2", "+5V"), ("TP3.1", "TP3", "+3V3"), ("TP4.1", "TP4", "GND"),
            ("TP12.1", "TP12", "GND"), ("TP8.1", "TP8", "PG_5V"), ("TP10.1", "TP10", "CANH"),
            ("TP11.1", "TP11", "CANL"), ("C4.1", "C4 +", "VIN_FILT"), ("L2.1", "L2 pad", "U2 switch node"),
            ("J1.1", "J1-1", "+12 V in"), ("J1.2", "J1-2", "GND"), ("J1.9", "J1-9", "GND"),
            ("J1.12", "J1-12", "SENS_5V"), ("J2.1", "J2-1", "GAUGE_12V"), ("J2.2", "J2-2", "GND"),
            ("J2.3", "J2-3", "CANH"), ("J2.4", "J2-4", "CANL")]
    return [w for w in want if w[0] in pads and pads[w[0]]["side"] in (side, "both")]


def font(size, bold=False):
    for f in (("arialbd.ttf" if bold else "arial.ttf"), "DejaVuSans.ttf"):
        try:
            return ImageFont.truetype(f, size)
        except OSError:
            pass
    return ImageFont.load_default()


F1, F2, FN = font(30, True), font(23), font(26, True)


def draw(render, pads, side, labels, colour, title, outname, number_j1=False):
    im = Image.open(render).convert("RGB")
    d = ImageDraw.Draw(im)
    W = im.size[0]
    items = []
    for key, name, sub in labels:
        ax, ay = to_px(pads[key]["x"], pads[key]["y"], side)
        w = max(d.textlength(name, font=F1), d.textlength(sub, font=F2)) + 24
        edge = 0.15 * (PX1 - PX0)
        region = "left" if ax < PX0 + edge else "right" if ax > PX1 - edge else ("up" if ay < (PY0 + PY1) / 2 else "down")
        items.append(dict(ax=ax, ay=ay, name=name, sub=sub, w=w, region=region))
    def layout(group, y):
        """One row, in anchor order, so leader lines never cross. Returns False if the row overflows."""
        group.sort(key=lambda i: i["ax"])
        gap = 12
        if sum(i["w"] for i in group) + gap * len(group) > W - 20:
            return False
        x = 10
        for it in group:  # push right
            it["x"] = max(it["ax"] - it["w"] / 2, x)
            x = it["x"] + it["w"] + gap
        x = W - 10
        for it in reversed(group):  # push left where the row ran off the right edge
            it["x"] = min(it["x"], x - it["w"])
            x = it["x"] - gap
        for it in group:
            it["y"] = y
        return True

    for region in ("left", "right"):  # pads near the board ends: a column in the side margin, in height order
        group = sorted((i for i in items if i["region"] == region), key=lambda i: i["ay"])
        y = 0
        for it in group:
            it["y"] = max(it["ay"] - 37, y)
            y = it["y"] + 74 + 14
            it["x"] = PX0 - 60 - it["w"] if region == "left" else PX1 + 60
        y = im.size[1] - 10
        for it in reversed(group):
            it["y"] = min(it["y"], y - 74)
            y = it["y"] - 14
    for up, y1, y2 in ((True, PY0 - 150, PY0 - 250), (False, PY1 + 70, PY1 + 170)):
        group = [i for i in items if i["region"] == ("up" if up else "down")]
        if not layout(group, y1):  # too many for one row: alternate between two
            group.sort(key=lambda i: i["ax"])
            layout(group[0::2], y1)
            layout(group[1::2], y2)
    for it in items:  # leader lines first, boxes on top
        if it["region"] in ("left", "right"):
            lx = it["x"] + it["w"] if it["region"] == "left" else it["x"]
            ly = it["y"] + 37
        else:
            lx = it["x"] + it["w"] / 2
            ly = it["y"] + 74 if it["region"] == "up" else it["y"]
        d.line([(lx, ly), (it["ax"], it["ay"])], fill=colour, width=3)
    for it in items:
        r = 9
        d.ellipse([it["ax"] - r, it["ay"] - r, it["ax"] + r, it["ay"] + r], outline=colour, width=4)
        d.rounded_rectangle([it["x"], it["y"], it["x"] + it["w"], it["y"] + 74], 10, fill="white", outline=colour,
                            width=4)
        d.text((it["x"] + 12, it["y"] + 6), it["name"], font=F1, fill="black")
        d.text((it["x"] + 12, it["y"] + 42), it["sub"], font=F2, fill=(60, 60, 60))
    if number_j1:  # pad numbers next to every J1 pad, for the neighbouring-pad checks
        j1 = {k: to_px(p["x"], p["y"], side) for k, p in pads.items() if k.startswith("J1.")}
        mid = sum(px for px, _ in j1.values()) / len(j1)
        for k, (px, py) in j1.items():
            tx = px + (26 if px > mid else -26 - d.textlength(k.split(".")[1], font=FN))  # outer side of its column
            d.text((tx, py - 15), k.split(".")[1], font=FN, fill="white", stroke_width=4, stroke_fill="black")
    d.text((30, 20), title, font=font(44, True), fill="black")
    bottom = max([it["y"] + 74 for it in items] + [PY1 + 40]) + 40
    im = im.crop((0, 0, W, min(bottom, im.size[1])))
    im = im.resize((im.size[0] * 3 // 4, im.size[1] * 3 // 4), Image.LANCZOS)
    im.save(os.path.join(OUT, outname), quality=88)
    print("wrote", outname, len(items), "labels")


def main():
    pcb, rdir = sys.argv[1], sys.argv[2]
    pads = load_pads(pcb)
    for side, view in (("top", "Top (U4 side)"), ("bottom", "Bottom (viewed from below, mirrored)")):
        render = os.path.join(rdir, f"render_{side}.png")
        draw(render, pads, side, power_labels(pads, side), (200, 30, 30),
             f"Brain Rev A - {view}: power and connector checks", f"power_{side}.jpg", number_j1=True)
        draw(render, pads, side, u4_labels(pads, side), (20, 110, 200),
             f"Brain Rev A - {view}: U4 probe points", f"u4_{side}.jpg")


if __name__ == "__main__":
    main()
