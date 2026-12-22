#!/usr/bin/env python3
"""Draws every picture of Velvet Vault and lists them in package.json.
Needs python3-cairo, numpy, Pillow and the Lato font (SIL Open Font License).

    crew.py  the three thieves    safes.py  24 safes    places.py  rooms, city, guards    loot.py  loot, icons"""
import glob, json, math, os, sys
import cairo
import numpy as np
from PIL import Image, ImageDraw, ImageFont
from art import Canvas
from vec import Vec
from crew import CREW, COOL, HAPPY, SHOCK
from safes import safe, star, K, W
from places import place, city, guard
from loot import loot, tool, lock
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); IMG = ROOT + '/resources/images/'
LATO = '/usr/share/fonts/truetype/lato/'
SIZES = {'emery': (200, 228), 'gabbro': (260, 260)}

def save(c, name): c.save(IMG + name + '.png', keep=(K, W))
def sheet(items, w, h, draw, cols=None):              # icons next to each other, all in one palette
    k = Canvas(w * len(items), h, clear=True)
    for i, n in enumerate(items): v = Vec(w, h); draw(v, n); k.paste(v.canvas(), i * w, 0)
    return k

# ---- metal: the picture holds the direction of the surface, the game makes light of it ----
def code(i): return (i >> 4 & 3, i >> 2 & 3, i & 3)
def metal(zones, n=118):
    k = Canvas(n, n, clear=True); x, y = k.X - (n - 1) / 2, k.Y - (n - 1) / 2; r = np.hypot(x, y); a = np.degrees(np.arctan2(y, x)) % 180
    s = np.floor(a / 180 * 14 + k.B).astype(int) % 14
    for r0, r1, kind in zones:                        # kind: 0 flat metal, 7 bevel, -1 enamel
        m = (r <= r0) & (r > r1)
        if kind < 0: k.put(m, code(15))
        else:
            for i in range(14): k.put(m & ((s + kind) % 14 == i), code(i + 1))
    return k

def logo():
    w, h = 184, 74; v = Vec(w, h); c = v.c
    f = cairo.ToyFontFace('Lato Black', cairo.FONT_SLANT_ITALIC, cairo.FONT_WEIGHT_NORMAL); c.set_font_face(f)
    def word(t, size, x, y, top, mid, low):
        c.set_font_size(size); c.move_to(x, y); c.text_path(t); p = c.copy_path()
        for col, lw in ((K, 11), ((3, 0, 2), 8), (K, 4.4)): c.new_path(); c.append_path(p); v.col(col); c.set_line_width(lw); c.stroke()
        c.new_path(); c.append_path(p); c.save(); c.clip(); y0 = y - size * .72
        for a, b, col in ((0, .42, top), (.42, .5, W), (.5, .62, low), (.62, 1.05, mid)): c.rectangle(0, y0 + size * .72 * a, w, size * .72 * (b - a) + .5); v.col(col); c.fill()
        c.restore()
    word('VELVET', 41, 9, 35, (3, 3, 1), (3, 2, 0), (3, 1, 0)); word('VAULT', 41, 38, 66, (3, 3, 1), (3, 2, 0), (3, 1, 0))
    for x, y, r in ((174, 12, 9), (24, 56, 7)): v.poly(star(x, y, r, r * .2, 4), W)
    return v.canvas()

# ---- letters ----
CHARS = "!%&'+,-./0123456789:<=>?ABCDEFGHIJKLMNOPQRSTUVWXYZ"
def font(name, file, size, bits):
    f = ImageFont.truetype(LATO + file, size); asc = -f.getbbox('H', anchor='ls')[1]; h = asc + max(2, size // 7); glyphs = []
    for ch in CHARS:
        im = Image.new('L', (60, h + 8), 0); ImageDraw.Draw(im).text((10, asc + 1), ch, 255, f, anchor='ls'); a = np.array(im) > 112; a = a[1:h + 1]
        xs = np.where(a.any(0))[0]; a = a[:, xs[0]:xs[-1] + 1]; assert a.shape[1] <= bits, (ch, a.shape); glyphs.append(a)
    t = 'uint32_t' if bits > 16 else 'uint16_t'
    out = f'#define {name}_H {h}\nstatic const uint8_t {name}_W[] = {{{", ".join(str(g.shape[1]) for g in glyphs)}}};\nstatic const {t} {name}_ROW[][{h}] = {{\n'
    for ch, g in zip(CHARS, glyphs): out += '  {' + ', '.join(hex(sum(1 << i for i in range(g.shape[1]) if r[i])) for r in g) + '},\n'
    return out + '};\n'

def main():
    os.makedirs(IMG, exist_ok=True)
    for f in glob.glob(IMG + '*.png'):
        if 'menu_icon' not in f: os.remove(f)
    names = []
    def add(res, c): save(c, res.lower()); names.append(res)
    def both(res, fn):
        for p, (w, h) in SIZES.items(): save(fn(w, h), f'{res.lower()}~{p}')
        names.append(res)
    for i in range(6): both(f'PLACE{i}', lambda w, h: place(i, w, h))
    both('CITY', lambda w, h: city(w, 104))
    for i in range(24): add(f'SAFE{i:02d}', safe(i))
    for i in range(6): add(f'LOOT{i}', sheet(range(i * 4, i * 4 + 4), 40, 40, loot))
    add('TOOLS', sheet(range(5), 28, 28, tool)); add('LOCKS', sheet(range(7), 22, 22, lock))
    add('GUARD0', guard(0)); add('GUARD1', guard(1)); add('LOGO', logo())
    add('METAL_DIAL', metal([(59, 51, 0), (51, 49, 7), (49, 33, -1), (33, 30, 7), (30, 12, 0), (12, 9.5, 7), (9.5, -1, 0)]))
    add('METAL_PLATE', metal([(59, 53, 0), (53, 50.5, 7), (50.5, -1, -1)]))
    add('METAL_RINGS', metal([(59, 57, 7), (57, 44, 0), (44, 42, 7), (42, 39, -1), (39, 37, 7), (37, 24, 0), (24, 22, 7), (22, -1, -1)]))
    for i, (n, f) in enumerate(CREW):
        for m, tilt in ((COOL, 0), (HAPPY, -.05), (SHOCK, .04)):
            v = Vec(132, 140, .64, 2, 6 + (tilt > 0) * 0, tilt); f(v, m); add(f'{n.upper()}{m}', v.canvas())
        v = Vec(260, 76, 1.55, -14, -108, -.07); f(v, (COOL, HAPPY, COOL)[i]); add(f'CUT{i}', v.canvas())
    p = ROOT + '/package.json'; j = json.load(open(p))
    j['pebble']['resources']['media'] = [m for m in j['pebble']['resources']['media'] if m['name'] == 'IMAGE_MENU_ICON'] + [{'type': 'bitmap', 'name': n, 'file': f'images/{n.lower()}.png'} for n in names]
    json.dump(j, open(p, 'w'), indent=2); open(p, 'a').write('\n')
    open(ROOT + '/src/c/fonts.h', 'w').write('// made by tools/gen_art.py from Lato Black (SIL Open Font License 1.1)\n#pragma once\n#include <stdint.h>\n#define FONT_CHARS "' + CHARS + '"\n' + font('SMALL', 'Lato-Black.ttf', 15, 16) + font('BIG', 'Lato-BlackItalic.ttf', 29, 32))
    for q in SIZES: print(q, sum(os.path.getsize(f) for f in glob.glob(IMG + '*.png') if '~' not in f or q in f), 'bytes of pictures')

if __name__ == '__main__': main()
