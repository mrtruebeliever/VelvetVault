"""Six rooms at night, the city of the title, and the guards."""
import math, random
import numpy as np
from art import Canvas
from vec import Vec
from safes import star, K, W, GOLD
S = 0

def over(k, v): k.paste(v.canvas() if isinstance(v, Vec) else v, 0, 0)

def checker(k, fy, a, b, a2, b2, cx):                # floor tiles in perspective
    m = k.Y >= fy; d = np.maximum(k.Y - fy, .5) + 9
    u = np.floor((k.X - cx) / d * .9 + 100).astype(int); q = np.floor(150 / d).astype(int); c = (u + q) % 2 == 0; far = d < 20 + 8 * k.B
    k.put(m & c & ~far, a); k.put(m & ~c & ~far, b); k.put(m & c & far, a2); k.put(m & ~c & far, b2)

def moonbeam(k, pts, c, amount=.35): k.mix(k.in_poly(pts), amount, c)

def skyline(v, w, base, seed, cols, lit, hmin, hmax, bw=(16, 30), signs=()):
    r = random.Random(seed); x = -6
    while x < w:
        b = r.randint(*bw); h = r.randint(hmin, hmax); v.poly([(x, base - h), (x + b, base - h), (x + b, base + 60), (x, base + 60)], cols[0]); v.poly([(x + b - 4, base - h), (x + b, base - h), (x + b, base + 60), (x + b - 4, base + 60)], cols[1])
        t = r.randint(0, 3)
        if t == 0: v.poly([(x + b / 2 - 1, base - h - 14), (x + b / 2 + 1, base - h - 14), (x + b / 2 + 1, base - h), (x + b / 2 - 1, base - h)], cols[0]); v.ell(x + b / 2, base - h - 14, 1.6, 1.6, (3, 0, 0))
        if t == 1: v.poly([(x + 3, base - h - 6), (x + b - 6, base - h - 6), (x + b - 6, base - h), (x + 3, base - h)], cols[0])
        for yy in range(int(base - h + 5), int(base) + 40, 7):
            for xx in range(int(x + 4), int(x + b - 6), 6):
                if r.random() < .42: v.c.rectangle(xx, yy, 3, 4); v.col(r.choice(lit)); v.c.fill()
        x += b + r.randint(0, 3)

def place(n, w, h):
    cx, fy = w // 2, h * 4 // 5; k = Canvas(w, h); v = Vec(w, h); r = random.Random(n)
    if n == 0:                                        # sweet shop
        k.shade(k.Y / fy, (1, 0, 2), (2, 0, 2), (3, 1, 2)); checker(k, fy, (3, 1, 2), (3, 2, 3), (2, 0, 2), (2, 1, 2), cx)
        for sy in (int(h * .36), int(h * .58)):
            for x in range(-4, w, 27):
                c = r.choice([(3, 0, 1), (0, 3, 2), (3, 3, 0), (3, 1, 0)]); v.rrect(x, sy - 28, 22, 28, 5, (1, 1, 3), K, 2); v.clip([(x + 1, sy - 16, 1), (x + 21, sy - 16, 1), (x + 21, sy - 1, 1), (x + 1, sy - 1, 1)])
                for i in range(9): v.ell(x + 4 + i % 3 * 7, sy - 14 + i // 3 * 6, 4, 4, c, K, 1)
                v.unclip(); v.rrect(x + 2, sy - 33, 18, 7, 2, (3, 2, 0), K, 2); v.curve([(x + 5, sy - 24), (x + 5, sy - 10)], W, 1.8)
            v.poly([(0, sy), (w, sy), (w, sy + 7), (0, sy + 7)], (2, 1, 0), K, 2)
        aw = int(h * .13)
        for i, x in enumerate(range(-6, w, 24)): c = (3, 0, 1) if i % 2 else W; v.shape([(x, 0, 1), (x + 24, 0, 1), (x + 24, aw, 1), (x + 12, aw + 11), (x, aw, 1)], c, K, 2.4)
        v.poly([(0, fy - 5), (w, fy - 5), (w, fy), (0, fy)], (3, 3, 1), K, 2)
    elif n == 1:                                      # museum
        k.shade(k.Y / fy, (0, 0, 1), (0, 0, 2), (0, 1, 2)); checker(k, fy, (1, 1, 2), (0, 0, 2), (0, 1, 2), (0, 0, 1), cx)
        v.shape([(cx - 48, int(h * .5), 1), (cx - 48, int(h * .2)), (cx, 6), (cx + 48, int(h * .2)), (cx + 48, int(h * .5), 1)], (0, 0, 1), (1, 1, 1), 5); v.ell(cx + 18, h * .17, 13, 13, (3, 3, 2)); v.ell(cx + 23, h * .16, 11, 11, (0, 0, 1)); [v.ell(cx + a, h * b, 1.2, 1.2, W) for a, b in ((-28, .16), (-12, .1), (-30, .3), (30, .3))]
        for x in (cx, cx - 24, cx + 24): v.curve([(x, 8), (x, h * .5)], (1, 1, 1), 2.4)
        for x in (22, w - 22):
            v.poly([(x - 14, 14), (x + 14, 14), (x + 14, fy), (x - 14, fy)], (2, 2, 2), K, 2.6); v.poly([(x + 5, 14), (x + 13, 14), (x + 13, fy), (x + 5, fy)], (1, 1, 2)); [v.curve([(x + q, 24), (x + q, fy - 10)], (1, 1, 1), 1.6) for q in (-7, 0, 7)]; v.rrect(x - 19, 4, 38, 13, 3, W, K, 2.6); v.rrect(x - 19, fy - 12, 38, 14, 3, (2, 2, 3), K, 2.6)
        for s in (-1, 1): v.curve([(cx + s * w * .33, fy + 12), (cx + s * w * .42, fy + 24), (cx + s * w * .56, fy + 8)], K, 7); v.curve([(cx + s * w * .33, fy + 12), (cx + s * w * .42, fy + 24), (cx + s * w * .56, fy + 8)], (3, 0, 1), 4); v.curve([(cx + s * w * .33, fy + 6), (cx + s * w * .33, fy + 34)], K, 6); v.curve([(cx + s * w * .33, fy + 6), (cx + s * w * .33, fy + 34)], (3, 2, 0), 3)
    elif n == 2:                                      # casino
        k.shade(k.Y / fy, (1, 0, 0), (2, 0, 0), (2, 0, 1)); m = k.Y >= fy; k.put(m, (0, 1, 0)); d = np.abs((k.X - cx) % 32 - 16) + np.abs((k.Y - fy) % 24 - 12) * 1.4; k.put(m & (d < 10), (0, 2, 1)); k.put(m & (d < 4), (3, 2, 0))
        for i in range(-1, w // 18 + 1): x = i * 18 + 6; k.put((k.Y < fy) & (np.abs(k.X - x - 4) < 3), (3, 0, 0)); k.put((k.Y < fy) & (np.abs(k.X - x + 5) < 2), (1, 0, 0))
        for i, x in enumerate(range(0, w + 40, 44)): v.shape([(x - 24, 0, 1), (x + 24, 0, 1), (x + 20, h * .1), (x, h * .17), (x - 20, h * .1)], (3, 0, 0), K, 2.6); v.curve([(x - 22, h * .08), (x, h * .15), (x + 22, h * .08)], (3, 2, 0), 3)
        for s, c in ((-1, (3, 0, 2)), (1, (0, 3, 3))):
            x = cx + s * w * .44; v.rrect(x - 21, h * .42, 42, fy - h * .42, 7, (1, 0, 2), K, 3); v.rrect(x - 16, h * .47, 32, 22, 3, W, K, 2); [v.rrect(x - 13 + i * 9, h * .47 + 4, 7, 14, 1, q) for i, q in enumerate(((3, 0, 0), (3, 3, 0), (0, 2, 0)))]; v.rrect(x - 21, h * .36, 42, 14, 6, c, K, 2.6); v.rrect(x - 14, h * .64, 28, 9, 3, (3, 2, 0), K, 2)
        v.poly([(0, fy - 6), (w, fy - 6), (w, fy), (0, fy)], (3, 2, 0), K, 2)
    elif n == 3:                                      # night train
        k.put(k.Y < h, (2, 1, 0)); m = k.Y < h * .13; k.shade(k.Y / (h * .13), (1, 0, 0), (2, 1, 0), mask=m); wy0, wy1 = int(h * .17), int(h * .55)
        k.shade((k.Y - wy0) / (wy1 - wy0), (0, 0, 1), (0, 0, 2), (1, 0, 2), mask=(k.Y >= wy0) & (k.Y < wy1)); k.disc(int(w * .8), int(h * .25), 11, (3, 3, 2))
        for i in range(26): x, y = r.randrange(w), r.randrange(wy0, wy1 - 30); k.rect(x, y, 1, 1, W)
        v.shape([(0, wy1, 1), (0, wy1 - 22), (w * .2, wy1 - 34), (w * .4, wy1 - 16), (w * .62, wy1 - 38), (w * .84, wy1 - 18), (w, wy1 - 30), (w, wy1, 1)], (0, 1, 1)); [v.poly([(x, wy1), (x + 7, wy1 - 20 - x % 9), (x + 14, wy1)], (0, 0, 0)) for x in range(-4, w, 13)]
        pw = w / 3
        for i in range(-1, 4): x = i * pw + pw / 2 - 2; v.poly([(x - 9, wy0 - 6), (x + 9, wy0 - 6), (x + 9, wy1 + 6), (x - 9, wy1 + 6)], (2, 1, 0), K, 2.4); v.curve([(x - 5, wy0), (x - 5, wy1)], (3, 2, 1), 1.6)
        for y in (wy0 - 7, wy1): v.poly([(0, y), (w, y), (w, y + 8), (0, y + 8)], (3, 2, 0) if y < wy1 else (2, 1, 0), K, 2.4)
        for i in range(-1, 4): x = i * pw + pw / 2 - 2; v.curve([(x, 0), (x, 10)], K, 4); v.shape([(x - 10, 26, 1), (x - 6, 12), (x + 6, 12), (x + 10, 26, 1)], (3, 3, 1), K, 2.4)
        for x in (-22, w - 46): v.rrect(x, h * .62, 68, h * .25, 12, (0, 2, 1), K, 3); v.rrect(x + 8, h * .66, 52, h * .1, 7, (1, 3, 2)); v.rrect(x - 4, h * .8, 76, 22, 8, (0, 1, 1), K, 3)
        k.shade((k.Y - h * .87) / (h * .13), (2, 0, 1), (1, 0, 1), mask=k.Y >= h * .87); v.poly([(0, h * .86), (w, h * .86), (w, h * .885), (0, h * .885)], (3, 2, 0))
    elif n == 4:                                      # penthouse
        k.shade(k.Y / fy, (0, 0, 1), (1, 0, 2), (2, 0, 2), (3, 1, 2)); k.disc(int(w * .22), int(h * .2), 17, (3, 3, 2)); k.disc(int(w * .22) + 6, int(h * .2) - 3, 3, (3, 2, 1)); k.disc(int(w * .22) - 7, int(h * .2) + 6, 2, (3, 2, 1))
        a = Vec(w, h); skyline(a, w, fy - 26, 5, ((1, 0, 2), (1, 0, 1)), [(3, 1, 2), (2, 0, 2)], 40, 96); skyline(a, w, fy - 4, 9, ((0, 0, 1), K), [(3, 3, 1), (0, 3, 3), (3, 0, 2)], 16, 60); over(k, a)
        m = k.Y >= fy; k.shade((k.Y - fy) / (h - fy), (2, 1, 2), (1, 0, 1), (0, 0, 1), mask=m); [k.mix(m & (np.abs(k.X - x) < 7), .4, c) for x, c in ((w * .22, (3, 3, 2)), (w * .6, (0, 3, 3)), (w * .85, (3, 0, 2)))]
        for x in (w * .02, w * .36, w * .66, w * .98): v.curve([(x, 0), (x, fy)], K, 6); v.curve([(x - 1, 0), (x - 1, fy)], (1, 1, 2), 2)
        v.poly([(0, fy - 4), (w, fy - 4), (w, fy + 1), (0, fy + 1)], (2, 2, 3), K, 2)
        px = w - 17; v.poly([(px - 13, fy - 4), (px + 13, fy - 4), (px + 9, fy + 26), (px - 9, fy + 26)], W, K, 3)
        for a1, l in ((-2.6, 40), (-2.1, 52), (-1.6, 60), (-1.1, 50), (-.6, 36)): x1, y1 = px + math.cos(a1) * l * .8, fy - 4 + math.sin(a1) * l; v.shape([(px - 3, fy - 4, 1), ((px + x1) / 2 - 7, (fy + y1) / 2 - 8), (x1, y1, 1), ((px + x1) / 2 + 7, (fy + y1) / 2 - 2)], (0, 2, 1), K, 2)
        v.rrect(-18, fy - 22, 50, 40, 9, (3, 0, 1), K, 3); v.rrect(-14, fy - 18, 40, 9, 4, (3, 1, 2))
    else:                                             # moon bank
        k.shade(k.Y / fy, (0, 0, 0), (0, 0, 1), (0, 0, 2))
        for i in range(70): x, y = r.randrange(w), r.randrange(int(fy)); k.rect(x, y, 1 + (i % 9 == 0), 1 + (i % 9 == 0), W if i % 3 else (1, 2, 3))
        ex, ey = int(w * .8), int(h * .22); v.ell(ex, ey, 24, 24, (0, 1, 3), (1, 3, 3), 2); v.clip_ell(ex, ey, 23, 23); v.shape([(ex - 20, ey - 14), (ex - 4, ey - 18), (ex + 2, ey - 4), (ex - 10, ey + 6)], (0, 2, 1)); v.shape([(ex + 4, ey + 2), (ex + 18, ey - 2), (ex + 14, ey + 18), (ex + 2, ey + 14)], (0, 2, 1)); v.curve([(ex - 20, ey - 4), (ex, ey), (ex + 20, ey - 8)], W, 3); v.shape([(ex + 8, ey - 26), (ex + 28, ey), (ex + 6, ey + 28), (ex + 17, ey)], (0, 0, 1)); v.unclip()
        v.shape([(0, fy, 1), (0, fy - 16), (w * .16, fy - 30), (w * .3, fy - 12), (w * .55, fy - 20), (w * .8, fy - 34), (w, fy - 18), (w, fy, 1)], (1, 1, 2)); 
        k2 = k.Y >= fy - 6; k.shade((k.Y - fy) / (h - fy), (2, 2, 3), (2, 2, 2), (1, 1, 2), mask=k2)
        for x, y, rx in ((w * .1, fy + 12, 14), (w * .9, fy + 8, 12), (w * .35, h - 8, 16), (w * .78, h - 14, 11)): v.ell(x, y, rx, rx * .32, (1, 1, 2)); v.ell(x, y + 1.6, rx * .8, rx * .2, (2, 2, 2))
        v.curve([(-10, fy), (w * .06, h * .3), (w * .3, 8), (w * .5, 1), (w * .7, 8), (w * .94, h * .3), (w + 10, fy)], (1, 3, 3), 2.4)
        for x in (w * .055, w * .945): v.rrect(x - 13, fy - 44, 26, 52, 6, (2, 2, 3), K, 3); v.rrect(x - 8, fy - 38, 16, 12, 2, (0, 3, 3), K, 2); [v.ell(x - 6 + i * 6, fy - 18, 2, 2, c) for i, c in enumerate(((3, 0, 0), (3, 3, 0), (0, 3, 0)))]
    if n in (3, 5):                                   # floors were painted after the shapes
        pass
    over(k, v)
    return k

def city(w, h):                                       # strip behind the crew on the title
    v = Vec(w, h); skyline(v, w, h - 22, 21, ((1, 0, 2), (1, 0, 1)), [(3, 1, 2), (2, 0, 3)], 34, h - 40, (18, 30)); skyline(v, w, h - 2, 4, ((0, 0, 1), K), [(3, 3, 1), (0, 3, 3), (3, 0, 2)], 10, h * 6 // 10, (20, 34))
    return v.canvas()

def guard(n):                                         # 78 x 104, peeps in from the left with a torch
    v = Vec(78, 104)
    if n == 0:
        b, d = (0, 1, 2), (0, 0, 1); sk, ss = (3, 2, 1), (2, 1, 1)
        v.shape([(-6, 104, 1), (-4, 66), (12, 56), (38, 58), (52, 74), (54, 104, 1)], b, K, 3.4); v.shape([(38, 62), (50, 76), (52, 104, 1), (38, 104, 1)], d); v.poly([(14, 58), (30, 58), (24, 88)], (3, 0, 0), K, 2); [v.ell(34, 76 + i * 12, 2.6, 2.6, (3, 2, 0), K, 1.4) for i in range(3)]; v.poly(star(6, 78, 7), (3, 3, 0), K, 1.6)
        v.shape([(0, 34), (4, 20), (24, 14), (42, 20), (46, 36), (44, 52), (28, 64), (8, 60), (0, 48)], sk, K, 3.2); v.shape([(4, 52), (22, 58), (44, 48), (40, 58), (24, 63), (10, 60)], ss)
        for x in (19, 35): v.ell(x, 36, 6.4, 7.4, W, K, 2); v.ell(x + 2, 38, 2.8, 3.6, K); v.poly([(x - 7, 28), (x + 7, 28), (x + 7, 35), (x - 7, 35)], ss); v.curve([(x - 7, 35), (x + 7, 35)], K, 2.4)
        v.ell(29, 45, 8, 6.4, (3, 1, 1), K, 2.4); v.ell(27, 43, 2.4, 1.6, (3, 2, 2)); v.shape([(28, 50, 1), (14, 48), (2, 57, 1), (15, 60), (28, 55, 1), (41, 60), (54, 55, 1), (42, 48)], (2, 1, 0), K, 2.4)
        v.shape([(-2, 26, 1), (0, 6), (24, -2), (46, 6), (50, 24, 1), (24, 19)], b, K, 3.2); v.shape([(6, 25, 1), (28, 19), (52, 24), (60, 31, 1), (34, 28)], K, K, 2); v.poly(star(26, 10, 7.5), (3, 3, 0), K, 1.8)
        v.curve([(44, 84), (60, 78)], K, 15); v.curve([(44, 84), (60, 78)], b, 10)
    else:
        b, d = (2, 2, 3), (1, 1, 2)
        v.rrect(-8, 60, 60, 50, 12, b, K, 3.4); v.rrect(34, 64, 14, 46, 6, d); v.rrect(6, 72, 24, 16, 3, (0, 1, 2), K, 2.4); [v.ell(11 + i * 7, 80, 2.4, 2.4, c) for i, c in enumerate(((3, 0, 0), (3, 3, 0), (0, 3, 1)))]
        v.rrect(16, 50, 14, 14, 2, d, K, 2.6); v.rrect(-4, 16, 54, 38, 12, b, K, 3.4); v.rrect(36, 20, 11, 30, 5, d); v.rrect(4, 24, 40, 17, 8, K); v.rrect(9, 28, 12, 9, 3, (3, 0, 0)); v.rrect(27, 28, 12, 9, 3, (3, 0, 0)); v.ell(13, 31, 2, 2, W); v.ell(31, 31, 2, 2, W); [v.curve([(12 + i * 6, 45), (12 + i * 6, 49)], K, 2) for i in range(5)]
        v.shape([(0, 18, 1), (2, 4), (24, -1), (44, 4), (48, 18, 1), (24, 15)], (0, 1, 2), K, 3); v.poly(star(24, 9, 6.5), (3, 3, 0), K, 1.6); v.curve([(44, 86), (60, 78)], K, 14); v.curve([(44, 86), (60, 78)], d, 9)
    v.poly([(56, 70), (70, 65), (74, 80), (60, 86)], (1, 1, 1), K, 3); v.poly([(69, 63), (76, 60), (78, 83), (74, 82)], (3, 3, 1), K, 2.4)
    return v.canvas()
