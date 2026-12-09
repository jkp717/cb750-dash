"""Tiny s-expression helpers for KiCad files."""
import re

BS = chr(92)


def block_at(t, i):
    d = 0
    q = False
    for j in range(i, len(t)):
        c = t[j]
        if c == '"' and t[j - 1] != BS:
            q = not q
        if q:
            continue
        if c == '(':
            d += 1
        elif c == ')':
            d -= 1
            if d == 0:
                return t[i:j + 1]


def find_symbol_def(t, name):
    m = re.search(r'\(symbol "' + re.escape(name) + r'"\s', t)
    return block_at(t, m.start()) if m else None


def pins(sym):
    out = []
    for m in re.finditer(r'\(pin (\w+) (\w+)\s*\(at ([-\d.]+) ([-\d.]+) (\d+)\)\s*\(length ([\d.]+)\)(?:\s*\(hide yes\))?\s*\(name "([^"]*)".*?\(number "([^"]*)"', sym, re.S):
        out.append(dict(type=m[1], x=float(m[3]), y=float(m[4]), ang=int(m[5]), len=float(m[6]), name=m[7], num=m[8]))
    return out
