"""Snap a KiCad schematic's connection points back onto the 1.27 mm grid.

Usage: py -3 snapgrid.py <sheet.kicad_sch> [...]   (close the schematic in KiCad first)

Moves each symbol to the nearest grid point and shifts its fields by the same amount (pin offsets of all
symbols in this project are on the grid, so the pins land on the grid too). Wire/bus ends, labels, junctions and
no-connect flags snap to the nearest grid point. Text notes and the sheet's own layout are left alone.
Check the result: ERC + tools/checknet.py (two points closer than half a grid could merge).
"""
import re, sys, os
sys.path.insert(0, os.path.dirname(__file__))
import sx

G = 1.27
import math
sn = lambda v: round(math.floor(v / G + 0.5 + 1e-6) * G, 4)  # halves always round up, so a part and its wire agree
fmt = lambda v: f'{v:.4f}'.rstrip('0').rstrip('.')
AT = re.compile(r'\(at (-?[\d.]+) (-?[\d.]+)((?: -?[\d.]+)?)\)')


def pin_offsets_on_grid(t):
    bad = []
    for m in re.finditer(r'\(pin \w+ \w+\s*\(at (-?[\d.]+) (-?[\d.]+)', t):
        for v in map(float, m.groups()):
            if abs(v / G - round(v / G)) > 1e-6:
                bad.append(v)
    return bad


def snap_file(path):
    t = open(path, encoding='utf-8').read()
    lib_end = t.index('(lib_symbols')
    lib_end = lib_end + len(sx.block_at(t, lib_end))
    bad = pin_offsets_on_grid(t[:lib_end])
    if bad:
        raise SystemExit(f'{path}: symbol pin offsets off grid {bad[:5]}; not safe')
    head, body = t[:lib_end], t[lib_end:]
    out, i, n = [], 0, 0
    # top-level items of the schematic body start with "\n\t(" at depth 1
    for m in re.finditer(r'\n\t\((symbol|wire|bus|label|global_label|hierarchical_label|junction|no_connect)\b', body):
        if m.start() < i:
            continue
        blk = sx.block_at(body, m.start() + 2)
        kind = m.group(1)
        if kind == 'symbol':
            a = AT.search(blk)
            x, y = float(a[1]), float(a[2])
            dx, dy = sn(x) - x, sn(y) - y
            if abs(dx) > 1e-6 or abs(dy) > 1e-6:
                n += 1
                # shift the symbol and its fields; leave pin/instance blocks (no coordinates) alone
                blk = AT.sub(lambda a: f'(at {fmt(float(a[1]) + dx)} {fmt(float(a[2]) + dy)}{a[3]})', blk)
        elif kind in ('wire', 'bus'):
            new = re.sub(r'\(xy (-?[\d.]+) (-?[\d.]+)\)', lambda a: f'(xy {fmt(sn(float(a[1])))} {fmt(sn(float(a[2])))})', blk)
            n += new != blk
            blk = new
        else:
            a = AT.search(blk)
            x, y = float(a[1]), float(a[2])
            dx, dy = sn(x) - x, sn(y) - y
            if abs(dx) > 1e-6 or abs(dy) > 1e-6:
                n += 1
                blk = AT.sub(lambda a: f'(at {fmt(float(a[1]) + dx)} {fmt(float(a[2]) + dy)}{a[3]})', blk)
        out.append(body[i:m.start() + 2] + blk)
        i = m.start() + 2 + len(sx.block_at(body, m.start() + 2))
    out.append(body[i:])
    nl = '\r\n' if '\r\n' in t else '\n'
    res = head + ''.join(out)
    open(path, 'w', encoding='utf-8', newline='').write(res)
    print(f'{os.path.basename(path)}: {n} items snapped')


for p in sys.argv[1:]:
    snap_file(p)
