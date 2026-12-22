"""24 safes, drawn on 160 x 166 and saved 1.1 times as big; the game puts the lock (a disc of 118) in the middle."""
import math
from vec import Vec
K = (0, 0, 0); W = (3, 3, 3)
SCALE = 1.1
SW, SH, SX, SY = 176, 183, 80, 86                     # the lock sits at SX, SY (times SCALE)
GOLD = ((3, 2, 0), (2, 1, 0), (3, 3, 1)); CHROME = ((2, 2, 2), (1, 1, 1), W); COPPER = ((3, 1, 0), (2, 0, 0), (3, 2, 1)); WHITE = (W, (2, 2, 3), W)

def star(x, y, r, r2=None, n=5, a0=-math.pi / 2):
    r2 = r2 or r * .45
    return [(x + math.cos(a0 + i * math.pi / n) * (r2 if i & 1 else r), y + math.sin(a0 + i * math.pi / n) * (r2 if i & 1 else r)) for i in range(2 * n)]

BOX = [(14, 22), (22, 14), (138, 14), (146, 22), (146, 148), (138, 156), (22, 156), (14, 148)]
ROUND = [(SX + math.cos(a * math.pi / 12) * 73, SY + math.sin(a * math.pi / 12) * 73) for a in range(24)]
HEX = [(40, 14), (120, 14), (154, 60), (154, 112), (120, 156), (40, 156), (6, 112), (6, 60)]
ARCH = [(12, 154), (12, 76), (20, 44), (44, 20), (80, 11), (116, 20), (140, 44), (148, 76), (148, 154)]
EGG = [(80, 8), (120, 24), (146, 70), (150, 106), (128, 146), (80, 160), (32, 146), (10, 106), (14, 70), (40, 24)]
COFFIN = [(46, 8), (114, 8), (152, 56), (140, 158), (20, 158), (8, 56)]
OCT = [(48, 10), (112, 10), (152, 50), (152, 116), (112, 158), (48, 158), (8, 116), (8, 50)]
SHARP = {id(HEX), id(COFFIN), id(OCT), id(ARCH)}

def outline(v, shape, fill, line=K, lw=4):
    if shape is EGG or shape is ROUND: v.shape(shape, fill, line, lw)
    elif shape is ARCH: v.shape([(*p, 1) if i in (0, 8) else p for i, p in enumerate(shape)], fill, line, lw)
    else: v.poly(shape, fill, line, lw)

def inner(shape, k):                                  # the same outline, smaller
    return [(SX + (x - SX) * k, SY + (y - SY) * k) for x, y in shape]

def base(v, shape, body, trim, feet=True):
    b, d, l = body; t, td, tl = trim
    if feet:
        for x in (30, 112): v.rrect(x, 148, 20, 17, 3, td, K, 3); v.rrect(x + 3, 151, 8, 6, 2, tl)
    outline(v, shape, b)
    v.clip([(*p, 1) for p in shape] if shape not in (EGG, ROUND) else shape)
    v.poly([(96, 0), (170, 0), (170, 170), (0, 170), (0, 160), (108, 160), (134, 130), (138, 40)], d)      # shadow right and below
    v.poly([(0, 0), (90, 0), (80, 12), (30, 18), (20, 40), (18, 120), (0, 130)], l)                          # light from the left
    v.unclip()

def door(v, shape, body, trim, k=.87):                # a raised edge around the lock
    b, d, l = body; t, td, tl = trim; q = inner(shape, k); r = shape in (EGG, ROUND)
    f = (lambda p, *a: v.shape(p, *a)) if r else (lambda p, *a: v.shape([(*c, 1) if i in (0, 8) else c for i, c in enumerate(p)], *a)) if shape is ARCH else (lambda p, *a: v.poly(p, *a))
    f(q, None, K, 6.5); f(q, None, t, 3.6); f([(x - .8, y - .8) for x, y in q][:len(q) // 2 + 1] if 0 else inner(shape, k), None, t, 3.4)
    f(inner(shape, k * .985), None, tl, 1.1)

def ring(v, trim, r=60):                              # the seat of the lock
    t, td, tl = trim
    v.ell(SX, SY, r, r, td, K, 3); v.ell(SX - 1, SY - 1, r - 3, r - 3, t); v.ell(SX + 1, SY + 1.5, r - 5, r - 5, td); v.ell(SX, SY, 53.4, 53.4, K)

def hinges(v, trim, x=8):
    t, td, tl = trim
    for y in (46, 112): v.rrect(x - 6, y, 13, 22, 4, t, K, 3); v.rrect(x - 3, y + 3, 4, 15, 2, tl); v.rrect(x + 2, y + 3, 3, 15, 1, td)

def rivets(v, shape, k, trim, n=None):
    q = inner(shape, k); t, td, tl = trim; pts = []
    for (x0, y0), (x1, y1) in zip(q, q[1:] + q[:1]):
        l = math.dist((x0, y0), (x1, y1)); m = max(1, round(l / 17))
        pts += [(x0 + (x1 - x0) * i / m, y0 + (y1 - y0) * i / m) for i in range(m)]
    for x, y in pts:
        if math.hypot(x - SX, y - SY) > 62: v.ell(x, y, 3.6, 3.6, td, K, 1.6); v.ell(x - .8, y - .8, 1.9, 1.9, tl)

def gloss(v, c=W):
    v.curve([(24, 58), (25, 36), (34, 26), (52, 22)], c, 4); v.ell(24, 70, 2.3, 3, c)

def bow(v, x, y, c, d):
    v.shape([(x, y, 1), (x - 26, y - 14), (x - 28, y + 10)], c, K, 3); v.shape([(x, y, 1), (x + 26, y - 14), (x + 28, y + 10)], c, K, 3)
    v.curve([(x - 8, y), (x - 19, y - 3)], d, 3); v.curve([(x + 8, y), (x + 19, y - 3)], d, 3); v.ell(x, y, 7, 7, c, K, 3); v.ell(x - 2, y - 2, 2, 2, W)

def crown(v, x, y, s=1.0):
    p = [(-20, 8), (-24, -12), (-11, -3), (0, -18), (11, -3), (24, -12), (20, 8)]; v.poly([(x + a * s, y + b * s) for a, b in p], (3, 2, 0), K, 3)
    v.poly([(x + a * s, y + b * s) for a, b in [(2, 6), (2, -12), (10, 1), (21, -7), (18, 6)]], (2, 1, 0))
    for a, b, c in ((-24, -13, (3, 0, 1)), (0, -19, (0, 2, 3)), (24, -13, (3, 0, 1))): v.ell(x + a * s, y + b * s, 4 * s, 4 * s, c, K, 2)

def safe(n):
    v = Vec(SW, SH, SCALE); c = v.c
    pink, red, purple = ((3, 1, 2), (3, 0, 1), (3, 2, 3)), ((3, 0, 0), (2, 0, 0), (3, 1, 1)), ((2, 0, 3), (1, 0, 2), (3, 1, 3))
    if n == 0:                                        # peppermint tin
        base(v, BOX, pink, WHITE); v.clip([(*p, 1) for p in BOX])
        for x in range(-150, 170, 30): v.poly([(x, 170), (x + 14, 170), (x + 134, 0), (x + 120, 0)], W)
        v.poly([(136, 14), (150, 14), (150, 160), (20, 160), (136, 148)], (3, 0, 1)); v.unclip(); outline(v, BOX, None)
        door(v, BOX, pink, WHITE); ring(v, pink); hinges(v, WHITE)
        v.curve([(80, 14), (80, 6)], (0, 2, 0), 4); v.ell(80, 9, 10, 9, (3, 0, 0), K, 3); v.ell(77, 6, 3, 2, W)
    elif n == 1:                                      # donut
        base(v, ROUND, ((3, 2, 1), (2, 1, 0), (3, 3, 2)), GOLD)
        v.shape([(SX + math.cos(a * math.pi / 14) * (67 + 3.5 * (-1) ** a), SY - 1 + math.sin(a * math.pi / 14) * (66 + 3.5 * (-1) ** a)) for a in range(28)], (3, 1, 2), K, 2.5)
        cols = [(3, 3, 0), (0, 3, 3), W, (1, 3, 0), (3, 0, 0)]
        for i in range(34):
            a = i * 2.399; r = 61 + (i % 3) * 3.2; x, y = SX + math.cos(a) * r, SY + math.sin(a) * r; q = a * 3
            v.curve([(x - math.cos(q) * 2.4, y - math.sin(q) * 2.4), (x + math.cos(q) * 2.4, y + math.sin(q) * 2.4)], cols[i % 5], 2.8)
        v.curve([(SX - 58, SY - 34), (SX - 46, SY - 50), (SX - 32, SY - 60)], W, 3); v.ell(SX, SY, 56, 56, (2, 1, 0), K, 3); v.ell(SX, SY, 53.4, 53.4, K)
    elif n == 2:                                      # gumball machine
        v.rrect(18, 128, 124, 34, 8, (2, 0, 0), K, 4); base(v, ARCH, red, CHROME, False)
        q = inner(ARCH, .9); v.shape([(*p, 1) if i in (0, 8) else p for i, p in enumerate(q)], (1, 2, 3), K, 3); v.clip([(*p, 1) for p in q])
        cols = [(3, 0, 1), (3, 3, 0), (0, 2, 1), (3, 1, 2), (1, 1, 3), (3, 2, 0), W]
        for i in range(90):
            x, y = 14 + (i * 37 % 135), 40 + (i * 53 % 118)
            if y > 30 + (x % 23): v.ell(x, y, 8, 8, cols[i % 7], K, 1.6); v.ell(x - 2.5, y - 2.5, 2.2, 1.8, W)
        v.unclip(); ring(v, red); v.rrect(50, 3, 60, 13, 6, (3, 0, 0), K, 3); v.ell(80, 4, 7, 5, (3, 3, 0), K, 2.5); gloss(v)
    elif n == 3:                                      # chocolate egg with a ribbon
        base(v, EGG, ((2, 1, 0), (1, 0, 0), (3, 2, 1)), GOLD); v.clip(EGG)
        for y in (34, 142): v.curve([(0, y - 6), (40, y + 6), (80, y - 6), (120, y + 6), (160, y - 6)], (3, 2, 1), 5)
        v.poly([(70, 0), (90, 0), (90, 170), (70, 170)], (3, 0, 1)); v.poly([(84, 0), (90, 0), (90, 170), (84, 170)], (2, 0, 1)); v.unclip(); outline(v, EGG, None)
        for i, (x, y) in enumerate(((32, 52), (24, 122), (128, 50), (137, 122), (48, 22), (112, 22))): v.poly(star(x, y, 6), (3, 3, 0), K, 1.5)
        ring(v, GOLD); bow(v, 80, 14, (3, 0, 1), (2, 0, 1)); gloss(v, (3, 2, 1))
    elif n == 4:                                      # a cat of old bronze
        g = ((0, 2, 1), (0, 1, 1), (1, 3, 2))
        for s in (1, -1): v.poly([(80 + s * 62, 40), (80 + s * 58, 2), (80 + s * 22, 20)], g[0], K, 4); v.poly([(80 + s * 55, 28), (80 + s * 53, 11), (80 + s * 36, 21)], (3, 1, 1))
        base(v, BOX, g, GOLD); door(v, BOX, g, GOLD); ring(v, GOLD)
        for s in (1, -1):
            for y in (132, 140, 148): v.curve([(80 + s * 40, 138), (80 + s * 74, y)], K, 2.4)
            v.shape([(80 + s * 40, 24, 1), (80 + s * 48, 20), (80 + s * 58, 24, 1), (80 + s * 49, 30)], (3, 3, 0), K, 2); v.curve([(80 + s * 49, 21), (80 + s * 49, 28)], K, 2.4)
        v.poly([(74, 148), (86, 148), (80, 154)], (3, 1, 1), K, 2)
    elif n == 5:                                      # a painting in a heavy frame
        base(v, BOX, GOLD, GOLD, False); v.rrect(23, 24, 114, 124, 2, (1, 0, 1), K, 3); v.poly([(23, 148), (60, 110), (90, 130), (137, 90), (137, 148)], (0, 1, 1)); v.ell(116, 44, 10, 10, (3, 2, 1)); v.poly([(23, 24), (60, 24), (23, 70)], (2, 0, 1))
        for x in range(26, 140, 18): v.ell(x, 18, 5, 4, (3, 3, 1), (2, 1, 0), 1.6); v.ell(x, 153, 5, 4, (2, 1, 0), K, 1.4)
        for y in range(34, 150, 18): v.ell(18, y, 4, 5, (3, 3, 1), (2, 1, 0), 1.6); v.ell(142, y, 4, 5, (2, 1, 0), K, 1.4)
        for x in (18, 142):
            for y in (18, 152): v.poly(star(x, y, 14, 8, 4), (3, 2, 0), K, 3); v.ell(x, y, 5, 5, (3, 0, 0), K, 2); v.ell(x - 1.5, y - 1.5, 1.5, 1.5, W)
        ring(v, GOLD); v.rrect(56, 151, 48, 13, 3, (3, 3, 1), K, 2.6); v.curve([(64, 157), (96, 157)], (2, 1, 0), 2.4)
    elif n == 6:                                      # rock with bones in it
        s = ((2, 2, 1), (1, 1, 1), (3, 3, 2)); base(v, HEX, s, COPPER, False); rk = ((2, 1, 1), (1, 1, 0), (3, 2, 1)); door(v, HEX, s, rk)
        for x, y, r in ((24, 34, 13), (138, 134, 14)):
            v.ell(x, y, r, r, (3, 3, 2), K, 2.6); pts = [(x + math.cos(t * .5) * (r - 3 - t * .55), y + math.sin(t * .5) * (r - 3 - t * .55)) for t in range(17)]; v.curve(pts, (2, 1, 1), 2)
        for x, y, a in ((132, 34, .6), (26, 134, -.6)):
            dx, dy = math.cos(a) * 11, math.sin(a) * 11; v.curve([(x - dx, y - dy), (x + dx, y + dy)], K, 9); [v.ell(x + q * dx + p * dy * .35, y + q * dy - p * dx * .35, 4.6, 4.6, W, K, 2) for q in (-1, 1) for p in (-1, 1)]; v.curve([(x - dx, y - dy), (x + dx, y + dy)], W, 5)
        ring(v, rk); v.curve([(70, 14), (74, 20), (68, 26)], K, 2); v.curve([(100, 156), (94, 150), (98, 144)], K, 2)
        for x in (20, 58, 96, 134): v.poly([(x - 9, 154), (x + 9, 154), (x, 166)], (3, 3, 2), K, 2.6)
    elif n == 7:                                      # sarcophagus
        base(v, COFFIN, GOLD, GOLD, False); v.clip([(*p, 1) for p in COFFIN])
        for y in range(12, 170, 18): v.poly([(0, y), (170, y), (170, y + 8), (0, y + 8)], (0, 1, 3)); v.poly([(128, y), (170, y), (170, y + 8), (124, y + 8)], (0, 0, 2))
        v.unclip(); outline(v, COFFIN, None); ring(v, GOLD)
        v.shape([(56, 26), (56, 8), (80, 0), (104, 8), (104, 26), (80, 34)], (3, 2, 1), K, 3)
        for s in (-1, 1): v.shape([(80 + s * 4, 14, 1), (80 + s * 12, 9), (80 + s * 20, 13, 1), (80 + s * 12, 18)], W, K, 2.4); v.ell(80 + s * 12, 13.5, 3, 3, K); v.curve([(80 + s * 20, 14), (80 + s * 26, 20)], K, 2.4)
        v.curve([(75, 25), (80, 27), (85, 25)], K, 2.4)
    elif n == 8:                                      # show lights
        base(v, BOX, purple, GOLD); door(v, BOX, purple, GOLD, .84); ring(v, GOLD); q = inner(BOX, .93); i = 0
        for (x0, y0), (x1, y1) in zip(q, q[1:] + q[:1]):
            m = max(1, round(math.dist((x0, y0), (x1, y1)) / 14))
            for k in range(m): i += 1; x, y = x0 + (x1 - x0) * k / m, y0 + (y1 - y0) * k / m; v.ell(x, y, 4.2, 4.2, [(3, 3, 0), (3, 1, 2), (0, 3, 3)][i % 3], K, 1.8); v.ell(x - 1.2, y - 1.2, 1.4, 1.4, W)
        v.poly(star(80, 14, 17), (3, 3, 0), K, 3); v.poly(star(78, 12, 7), W)
    elif n == 9:                                      # casino chip
        base(v, ROUND, red, GOLD); 
        for k in range(8):
            a = k * math.pi / 4 + .2; p = [(SX + math.cos(a + q) * r, SY + math.sin(a + q) * r) for q, r in ((-.17, 71.5), (.17, 71.5), (.17, 56), (-.17, 56))]; v.poly(p, W if k not in (0, 1, 2) else (2, 2, 3))
        for k in range(8): a = k * math.pi / 4 + .59; v.poly(star(SX + math.cos(a) * 65, SY + math.sin(a) * 65, 5, 3, 4), (3, 3, 0))
        v.shape(ROUND, None, K, 4); v.ell(SX, SY, 58, 58, (3, 2, 0), K, 3); v.ell(SX, SY, 53.4, 53.4, K)
    elif n == 10:                                     # black, with light strips
        bl = ((0, 0, 1), K, (1, 1, 1)); base(v, OCT, bl, CHROME)
        for k, c1, w in ((.93, (0, 1, 0), 6), (.93, (0, 3, 1), 3), (.93, (2, 3, 2), 1)): v.poly(inner(OCT, k), None, c1, w)
        ring(v, bl); v.ell(SX, SY, 61, 61, None, (0, 3, 1), 2.4)
        for x, y in ((28, 28), (132, 28), (28, 142), (132, 142)): v.ell(x, y, 6.5, 6.5, (3, 0, 0), K, 2.5); v.ell(x - 2, y - 2, 2, 2, W)
        v.curve([(20, 50), (20, 110)], (0, 3, 1), 2.4); v.curve([(140, 60), (140, 106)], (0, 2, 1), 2.4)
    elif n == 11:                                     # one armed bandit
        v.curve([(150, 100), (157, 96), (156, 50)], K, 8); v.curve([(150, 100), (157, 96), (156, 50)], (2, 2, 2), 4)
        base(v, ARCH, red, GOLD); door(v, ARCH, red, GOLD); ring(v, GOLD); v.ell(153, 44, 7, 7, (3, 3, 0), K, 3)
        for i, x in enumerate((26, 38, 122, 134)): v.poly(star(x, 146 - 0, 6), (3, 3, 0), K, 1.6)
        crown(v, 80, 17, 1.0); gloss(v)
    elif n == 12:                                     # front of a steam engine
        g = ((1, 1, 1), (0, 0, 1), (2, 2, 3)); v.rrect(4, 118, 152, 28, 6, (3, 0, 0), K, 4); v.rrect(8, 121, 144, 7, 3, (3, 1, 1))
        base(v, ROUND, g, GOLD, False)
        for k in range(20): a = k * math.pi / 10; v.ell(SX + math.cos(a) * 67.5, SY + math.sin(a) * 67.5, 3.2, 3.2, (3, 2, 0), K, 1.6)
        ring(v, GOLD, 60); v.poly([(24, 142), (136, 142), (156, 166), (4, 166)], (3, 0, 0), K, 3)
        for x in range(20, 150, 20): v.curve([(80 + (x - 80) * .8, 146), (x, 163)], (2, 0, 0), 3)
        v.rrect(64, 0, 32, 20, 6, (3, 2, 0), K, 3); v.ell(80, 10, 8, 8, W, K, 2.5); v.ell(80, 10, 5, 5, (3, 3, 1))
        for x in (16, 144): v.ell(x, 132, 9, 9, (2, 2, 2), K, 3); v.ell(x - 2, 130, 3, 3, W)
    elif n == 13:                                     # tunnel of bricks
        g = ((0, 1, 1), (0, 0, 1), (0, 2, 2)); base(v, ARCH, ((2, 1, 1), (1, 0, 1), (3, 1, 1)), GOLD, False); v.clip([(*p, 1) for p in ARCH])
        for r in range(12):
            for x in range(-10 + (r % 2) * 12, 170, 24): v.rrect(x, r * 14, 22, 12, 2, None, (1, 0, 0), 2)
        v.unclip(); outline(v, ARCH, None); ring(v, g); v.ell(SX, SY, 61, 61, None, (3, 3, 0), 2.2)
        for x in (10, 150): v.rrect(x - 8, 60, 16, 24, 5, (3, 3, 1), K, 3); v.rrect(x - 4, 63, 5, 16, 2, W); v.rrect(x - 9, 56, 18, 7, 3, g[0], K, 2.4)
        v.poly([(66, 26), (72, 4), (88, 4), (94, 26)], (3, 2, 1), K, 3); v.rrect(4, 154, 152, 11, 3, (1, 1, 1), K, 3)
    elif n == 14:                                     # travelling trunk
        l = ((2, 1, 0), (1, 0, 0), (3, 2, 1)); v.rrect(52, 0, 56, 26, 10, None, K, 10); v.rrect(52, 0, 56, 26, 10, None, (3, 2, 0), 5); base(v, BOX, l, GOLD, False)
        for x in (24, 122): v.rrect(x, 13, 15, 144, 1, (3, 1, 0), K, 2.6); v.curve([(x + 4, 18), (x + 4, 152)], (3, 2, 1), 1.6); v.rrect(x - 3, 20, 21, 13, 3, (3, 2, 0), K, 2.6)
        for x in (15, 145):
            for y in (15, 155): v.ell(x, y, 9, 9, (3, 2, 0), K, 3); v.ell(x - 2, y - 2, 2.5, 2.5, W)
        ring(v, GOLD); v.ell(48, 146, 9, 7, (0, 2, 3), K, 2); v.poly(star(48, 146, 4), W); v.rrect(96, 140, 20, 12, 2, (3, 0, 1), K, 2); v.curve([(100, 146), (111, 146)], W, 2.2)
    elif n == 15:                                     # station safe with a clock
        g = ((0, 2, 0), (0, 1, 0), (1, 3, 1)); base(v, BOX, g, GOLD); door(v, BOX, g, GOLD); rivets(v, BOX, .945, GOLD); ring(v, GOLD); hinges(v, GOLD)
        v.ell(80, 15, 15, 14.5, (3, 2, 0), K, 3); v.ell(80, 15, 10.5, 10.5, W, K, 2); v.curve([(80, 8), (80, 15), (85, 18)], K, 2.4)
    elif n == 16:                                     # front door with a bell
        w = ((2, 3, 3), (1, 2, 2), W); base(v, ARCH, w, GOLD, False); door(v, ARCH, w, GOLD, .89); ring(v, GOLD)
        for x in (16, 128): v.rrect(x + 1, 136, 14, 14, 2, (1, 2, 2), K, 2); v.rrect(x + 4, 139, 5, 5, 1, W)
        v.shape([(66, 22, 1), (69, 6), (80, 0), (91, 6), (94, 22, 1)], (3, 2, 0), K, 3); v.ell(80, 24, 4, 4, (3, 2, 0), K, 2); v.curve([(73, 17), (75, 8)], W, 2.6); v.rrect(2, 154, 156, 11, 3, (2, 1, 1), K, 3)
    elif n == 17:                                     # owl
        o = ((1, 1, 2), (0, 0, 2), (2, 2, 3))
        for s in (-1, 1): v.poly([(80 + s * 66, 48), (80 + s * 64, 2), (80 + s * 22, 18)], o[0], K, 4)
        base(v, EGG, o, GOLD, False); v.clip(EGG)
        for r in range(5):
            for x in range(4 + (r % 2) * 11, 160, 22): v.shape([(x - 11, 104 + r * 13, 1), (x, 118 + r * 13), (x + 11, 104 + r * 13, 1)], None, (2, 2, 3), 2.4)
        v.unclip(); outline(v, EGG, None); ring(v, GOLD)
        for s in (-1, 1): v.ell(80 + s * 27, 20, 13, 13, (3, 3, 1), K, 3); v.ell(80 + s * 25, 21, 6.5, 6.5, K); v.ell(80 + s * 25 - 2, 18, 2.4, 2.4, W); v.shape([(80 + s * 62, 72, 1), (80 + s * 78, 100), (80 + s * 62, 138, 1)], (0, 0, 2), K, 3); [v.ell(80 + s * 24 + q, 160, 4.5, 5.5, (3, 2, 0), K, 2) for q in (-8, 0, 8)]
        v.poly([(74, 24), (86, 24), (80, 34)], (3, 2, 0), K, 2.6)
    elif n == 18:                                     # brilliant
        g = ((1, 3, 3), (0, 1, 3), W); base(v, OCT, g, CHROME)
        q = inner(OCT, .83)
        for a, b in zip(OCT, q): v.curve([a, b], (0, 2, 3), 2.4)
        v.poly([OCT[7], OCT[0], q[0], q[7]], W); v.poly([OCT[2], OCT[3], q[3], q[2]], (0, 2, 3)); v.poly([OCT[4], OCT[5], q[5], q[4]], (0, 0, 2)); v.poly([OCT[3], OCT[4], q[4], q[3]], (0, 1, 2))
        v.poly(OCT, None, K, 4); v.poly(q, None, K, 2.6); ring(v, CHROME)
        for x, y, r in ((26, 30, 13), (140, 26, 8), (22, 128, 7)): v.poly(star(x, y, r, r * .22, 4), W, (0, 1, 3), 1)
    elif n == 19:                                     # solid gold, with taste
        base(v, BOX, GOLD, GOLD); door(v, BOX, GOLD, ((3, 0, 1), (2, 0, 0), (3, 2, 2))); ring(v, GOLD); hinges(v, GOLD)
        for x, y in ((29, 28), (131, 28), (29, 143), (131, 143)): v.shape([(x, y - 8, 1), (x + 7, y), (x, y + 8, 1), (x - 7, y)], (0, 2, 3), K, 2.4); v.ell(x - 2, y - 2, 2, 2, W)
        crown(v, 80, 18, 1.05); gloss(v)
    elif n == 20:                                     # landing module
        for s in (-1, 1): v.curve([(80 + s * 54, 130), (80 + s * 72, 158)], K, 9); v.curve([(80 + s * 54, 130), (80 + s * 72, 158)], (2, 2, 2), 4.5); v.rrect(80 + s * 66 - 13, 156, 26, 9, 4, (2, 2, 2), K, 3)
        v.curve([(112, 20), (128, 4)], K, 5); v.curve([(112, 20), (128, 4)], (2, 2, 2), 2); v.ell(130, 5, 5, 5, (3, 0, 0), K, 2.4)
        base(v, HEX, WHITE, GOLD, False); v.clip([(*p, 1) for p in HEX]); v.poly([(0, 118), (160, 118), (160, 160), (0, 160)], (3, 2, 0))
        for x in range(0, 160, 16): v.poly([(x, 118), (x + 9, 134), (x + 1, 160), (x - 6, 140)], (3, 3, 1)); v.poly([(x + 9, 134), (x + 15, 160), (x + 1, 160)], (2, 1, 0))
        v.unclip(); outline(v, HEX, None); door(v, HEX, WHITE, ((1, 2, 3), (0, 1, 3), W), .92); ring(v, CHROME)
        v.rrect(16, 60, 5, 40, 2, (0, 1, 3)); v.poly(star(36, 28, 7), (3, 0, 0))
    elif n == 21:                                     # robot head
        g = ((2, 2, 2), (1, 1, 2), W)
        for x in (4, 142): v.rrect(x, 66, 14, 40, 5, (3, 2, 0), K, 3); v.rrect(x + 3, 70, 4, 30, 2, (3, 3, 1))
        for s in (-1, 1): v.curve([(80 + s * 30, 16), (80 + s * 44, 4)], K, 6); v.curve([(80 + s * 30, 16), (80 + s * 44, 4)], (2, 2, 2), 2.6); v.ell(80 + s * 46, 5, 5, 5, (0, 3, 3), K, 2.4)
        base(v, BOX, g, CHROME); rivets(v, BOX, .93, CHROME); ring(v, ((1, 1, 2), (0, 0, 2), (2, 2, 3)))
        for s in (-1, 1): v.rrect(80 + s * 44 - 14, 17, 28, 12, 5, K, K, 3); v.ell(80 + s * 44, 23, 9, 4.5, (0, 3, 3)); v.ell(80 + s * 44 - 3, 21.5, 2.6, 1.6, W)
        v.rrect(54, 147, 52, 8, 2, K); [v.rrect(57 + i * 8, 148.5, 5, 5, 1, (0, 3, 1) if i % 3 else (3, 0, 0)) for i in range(6)]
    elif n == 22:                                     # space helmet
        for x in (2, 140): v.rrect(x, 62, 18, 46, 7, (3, 1, 0), K, 3.5); v.rrect(x + 3, 67, 5, 34, 2, (3, 2, 1))
        v.rrect(26, 142, 108, 22, 9, (2, 2, 3), K, 4); v.rrect(32, 147, 96, 5, 2, W); [v.rrect(40 + i * 17, 155, 10, 5, 2, [(3, 0, 0), (0, 2, 3), (3, 2, 0)][i % 3], K, 1.5) for i in range(5)]
        base(v, ROUND, WHITE, CHROME, False); ring(v, ((0, 1, 3), (0, 0, 2), (1, 3, 3)), 61); v.curve([(30, 50), (44, 34), (62, 24)], (1, 1, 2), 2); v.poly(star(80, 17, 7), (3, 0, 0), K, 1.6)
        v.curve([(140, 60), (150, 30), (146, 14)], K, 5); v.curve([(140, 60), (150, 30), (146, 14)], (2, 2, 2), 2); v.ell(146, 11, 5, 5, (3, 0, 0), K, 2.4)
    else:                                             # the Velvet Vault
        vv = ((2, 0, 2), (1, 0, 1), (3, 0, 2))
        for k in range(12):
            a = k * math.pi / 6 + .26; x, y = SX + math.cos(a) * 73, SY + math.sin(a) * 73; v.curve([(SX + math.cos(a) * 60, SY + math.sin(a) * 60), (x, y)], K, 16); v.curve([(SX + math.cos(a) * 60, SY + math.sin(a) * 60), (x, y)], (3, 2, 0) if 4 < k < 11 else (2, 1, 0), 10); v.ell(x - 1, y - 1, 2.5, 2.5, (3, 3, 2))
        r = [(SX + (x - SX) * .965, SY + (y - SY) * .965) for x, y in ROUND]; v.shape(r, vv[0], K, 4); v.clip(r); v.ell(SX + 26, SY + 30, 60, 60, vv[1]); v.ell(SX, SY, 60, 60, vv[0])
        for k in range(24): a = k * math.pi / 12; x, y = SX + math.cos(a) * 66, SY + math.sin(a) * 66; v.ell(x, y, 2.4, 2.4, (3, 3, 0), K, 1.4)
        v.unclip(); v.shape(r, None, K, 4); v.ell(SX, SY, 70, 70, None, (3, 2, 0), 2.4); ring(v, GOLD, 60)
        crown(v, 80, 17, .8)
    if n in (0, 4, 8, 14, 15, 21): gloss(v)
    return v.canvas()
