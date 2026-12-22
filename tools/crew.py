"""The crew: Vera (safes), Pip (gadgets and jumps) and Onyx (muscle and manners).
All three are drawn on the same 200 x 220 sheet, so they can be used at any size:
portraits, the title, and the close-up of the eyes when a lock pops."""
import math
K = (0, 0, 0)
W = (3, 3, 3)
COOL, HAPPY, SHOCK = 0, 1, 2

SKIN = {'vera': ((3, 2, 2), (2, 1, 2), (3, 3, 2)), 'pip': ((3, 2, 1), (2, 1, 1), (3, 3, 2)), 'onyx': ((2, 1, 0), (1, 0, 0), (3, 2, 1))}
IRIS = {'vera': ((2, 1, 0), (3, 2, 0), (3, 3, 1)), 'pip': ((2, 0, 1), (3, 1, 1), (3, 2, 2)), 'onyx': ((0, 1, 1), (0, 2, 1), (1, 3, 2))}

def eye(v, x, y, w, h, side, who, mood, wink=False, lash=1.0):
    """side: -1 left eye in the picture, 1 right one; the outer corner points that way."""
    d, m, l = IRIS[who]
    if wink:                                        # closed and laughing: a thick arch
        v.curve([(x - w * .55, y + h * .12), (x - w * .25, y - h * .22), (x + w * .1, y - h * .26), (x + w * .55, y + h * .12)], K, 5.2)
        v.curve([(x + side * w * .5, y + h * .08), (x + side * w * .72, y - h * .02)], K, 3)
        return
    top = [(x - side * w * .5, y - h * .02), (x - side * w * .28, y - h * .42), (x + side * w * .12, y - h * .5), (x + side * w * .46, y - h * .22), (x + side * w * .52, y + h * .06, 1)]
    low = [(x + side * w * .36, y + h * .42), (x, y + h * .52), (x - side * w * .32, y + h * .38)]
    if mood == COOL:                                # a lazy upper lid
        top = [(px, max(py, y - h * .3), *r) for px, py, *r in top]
    v.shape(top + low, W)
    v.clip(top + low)
    s = .62 if mood == SHOCK else 1.0
    ix, iy, rw, rh = x - side * w * .02 + (0 if mood == SHOCK else 2.5), y + h * .04, w * .33 * s, h * .47 * s
    v.ell(ix, iy, rw + 1.6, rh + 1.6, K); v.ell(ix, iy, rw, rh, m)
    v.c.save(); v.c.rectangle(ix - rw - 4, iy - rh - 4, 2 * rw + 8, rh * .95 + 4); v.c.clip(); v.ell(ix, iy, rw, rh, d); v.c.restore()
    v.ell(ix, iy + rh * .55, rw * .62, rh * .33, l)
    v.ell(ix, iy, rw * .42, rh * .46, K)
    v.ell(ix - rw * .42, iy - rh * .42, rw * .4, rh * .3, W); v.ell(ix + rw * .45, iy + rh * .42, rw * .2, rh * .16, W)
    v.poly([(x - w, y - h), (x + w, y - h), (x + w, y - h * .33), (x - w, y - h * .26)], None)
    v.c.save(); v.c.set_source_rgba(.35, .3, .6, .45); v.c.rectangle(x - w, y - h, 2 * w, h * .74); v.c.fill(); v.c.restore()
    v.unclip()
    # upper lash: a crescent, thick in the middle, with a flick at the outer corner
    up = [(px, py) for px, py, *_ in top]; f = 6.0 * lash
    v.shape([(up[0][0], up[0][1] + 1, 1), up[1], up[2], up[3], (up[4][0] + side * 7 * lash, up[4][1] - 6 * lash, 1), (up[4][0], up[4][1] + 2, 1),
             (up[3][0] - side * 1, up[3][1] + f), (up[2][0], up[2][1] + f), (up[1][0] + side * 2, up[1][1] + f * .8)], K)
    v.curve([(x + side * w * .42, y + h * .4), (x + side * w * .1, y + h * .54), (x - side * w * .2, y + h * .5)], K, 1.8)

def brow(v, x, y, w, side, mood, c, thick=4.5):
    a = {COOL: (3, -5, -1), HAPPY: (-2, -8, -2), SHOCK: (-6, -9, 2)}[mood]
    v.curve([(x - side * w * .5, y + a[0]), (x, y + a[1]), (x + side * w * .55, y + a[2])], K, thick + 2.2)
    v.curve([(x - side * w * .5, y + a[0]), (x, y + a[1]), (x + side * w * .55, y + a[2])], c, thick - .8)

def mouth(v, x, y, mood, who, dark):
    if mood == COOL:
        v.curve([(x - 11, y - 1), (x - 2, y + 3), (x + 9, y), (x + 14, y - 5)], K, 2.8); v.curve([(x - 4, y + 9), (x + 4, y + 9)], dark, 2)
    elif mood == HAPPY:
        m = [(x - 16, y - 5, 1), (x, y - 3), (x + 17, y - 7, 1), (x + 10, y + 11), (x - 1, y + 15), (x - 11, y + 9)]
        v.shape(m, (2, 0, 1)); v.clip(m); v.ell(x, y + 15, 10, 7, (3, 1, 1)); v.poly([(x - 18, y - 10), (x + 20, y - 12), (x + 20, y - 1), (x - 18, y + 1)], W); v.unclip(); v.shape(m, None, K, 2.4)
        if who == 'pip': v.poly([(x + 6, y - 2), (x + 13, y - 3), (x + 10, y + 5)], W, K, 1.2)
    else:
        m = [(x - 9, y - 4), (x, y - 8), (x + 10, y - 4), (x + 11, y + 9), (x, y + 13), (x - 10, y + 9)]
        v.shape(m, (2, 0, 1), K, 2.4); v.ell(x, y + 8, 6, 3, (3, 1, 1))

def face(v, who, mood, pts):
    b, s, l = SKIN[who]
    v.shape(pts, b, K, 3)
    v.clip(pts)
    v.shape([(140, 60), (150, 60), (150, 150), (104, 156), (124, 138), (134, 118), (135, 96)], s)       # shadow side
    v.unclip()

def blush(v, xs, y, c):
    for x in xs:
        for k in range(3): v.curve([(x - 7 + k * 6, y + 4), (x - 4 + k * 6, y - 3)], c, 2)

def drop(v, x, y):
    v.shape([(x, y - 13, 1), (x + 7, y + 2), (x, y + 8), (x - 7, y + 2)], (2, 3, 3), K, 2); v.ell(x - 2, y + 1, 1.8, 3, W)

FACE = [(56, 78), (57, 104), (66, 124), (84, 142), (98, 149), (112, 142), (131, 124), (141, 104), (142, 78), (120, 52), (80, 52)]

def vera(v, mood):
    hb, hd, hl, hx = (3, 0, 1), (2, 0, 1), (3, 2, 2), (1, 0, 1)
    # hair behind: a swinging bob
    v.shape([(100, 12), (50, 22), (28, 62), (26, 104), (14, 142, 1), (36, 140), (40, 156, 1), (62, 146), (140, 146), (160, 158, 1), (164, 140), (186, 144, 1), (174, 104), (172, 62), (150, 22)], hd, K, 3.5)
    v.shape([(60, 60), (52, 100), (60, 140), (140, 140), (148, 100), (140, 60)], hx)
    # neck and shoulders: a dark violet catsuit with a golden zip and a headset around the neck
    v.shape([(82, 126), (84, 166), (116, 166), (118, 126)], SKIN['vera'][0], K, 3); v.shape([(83, 140), (100, 152), (117, 138), (117, 160), (106, 163), (90, 156)], SKIN['vera'][1])
    v.shape([(6, 224, 1), (16, 190), (46, 172), (78, 158), (100, 170), (122, 158), (154, 172), (184, 190), (194, 224, 1)], (1, 0, 2), K, 3.5)
    v.shape([(130, 172), (156, 178), (184, 194), (192, 224, 1), (150, 224, 1), (146, 196)], (0, 0, 1)); v.curve([(24, 198), (44, 182), (66, 172)], (2, 1, 3), 4)
    v.shape([(76, 156, 1), (100, 172), (124, 156, 1), (128, 170), (101, 190), (72, 170)], (2, 0, 2), K, 3)
    v.curve([(101, 190), (101, 222)], K, 6); v.curve([(101, 190), (101, 222)], (3, 2, 0), 3); v.ell(101, 192, 5, 6, (3, 3, 0), K, 2)
    face(v, 'vera', mood, FACE)
    if mood != SHOCK: blush(v, (66, 128), 122, (3, 1, 1))
    v.shape([(57, 78), (70, 88), (92, 84), (108, 92), (128, 84), (141, 90), (141, 70), (100, 50), (60, 62)], SKIN['vera'][1])       # shadow of the fringe
    eye(v, 76, 104, 37, 42, -1, 'vera', mood); eye(v, 123, 104, 37, 42, 1, 'vera', mood, wink=mood == HAPPY)
    v.curve([(101, 122), (103, 125)], SKIN['vera'][1], 2.6)
    mouth(v, 100, 133, mood, 'vera', SKIN['vera'][1])
    # fringe swept to one side
    v.shape([(108, 14), (66, 18), (40, 48), (36, 92), (44, 124, 1), (54, 96), (60, 80), (62, 100, 1), (76, 76), (92, 62), (90, 88, 1), (106, 72), (120, 56), (126, 84, 1), (138, 74), (144, 92), (152, 126, 1), (163, 90), (160, 48), (138, 20)], hb, K, 3.5)
    v.shape([(112, 18), (138, 24), (156, 50), (159, 90), (152, 114, 1), (148, 80), (134, 48)], hd)
    v.shape([(48, 62, 1), (64, 46), (86, 38), (108, 38), (98, 46), (92, 44), (84, 52, 1), (78, 48), (68, 60, 1), (62, 57), (52, 74, 1)], hl)
    v.curve([(70, 26), (56, 44), (50, 62)], hd, 2.2); v.curve([(100, 24), (94, 42), (78, 66)], hd, 2.2); v.curve([(118, 28), (120, 44), (112, 62)], hx, 2.2)
    # one loose strand on top, golden earring
    v.shape([(104, 16), (96, 0), (112, -6), (128, 2, 1), (114, 4), (114, 16)], hb, K, 3)
    v.ell(152, 132, 5, 7, None, (3, 3, 0), 3)
    brow(v, 77, 80, 30, -1, mood, hd); brow(v, 122, 80, 30, 1, mood, hd)
    if mood == SHOCK: drop(v, 40, 60)

def pip(v, mood):
    hb, hd, hl, hx = (0, 3, 2), (0, 2, 2), (2, 3, 3), (0, 1, 1)
    # spikes behind
    v.shape([(100, 8), (78, 20), (54, 8, 1), (52, 30), (22, 28, 1), (36, 52), (6, 66, 1), (32, 80), (14, 108, 1), (42, 108), (44, 128, 1), (156, 128, 1), (160, 108), (186, 106, 1), (168, 80), (194, 62, 1), (166, 52), (178, 26, 1), (148, 30), (142, 6, 1), (122, 20)], hd, K, 3.5)
    v.shape([(84, 126), (84, 166), (116, 166), (116, 126)], SKIN['pip'][0], K, 3); v.shape([(85, 140), (100, 152), (115, 138), (115, 160), (90, 158)], SKIN['pip'][1])
    # hoodie
    v.shape([(8, 224, 1), (18, 190), (48, 174), (76, 160), (100, 178), (124, 160), (152, 174), (182, 190), (192, 224, 1)], (3, 3, 0), K, 3.5)
    v.shape([(140, 172), (160, 178), (182, 194), (190, 224, 1), (152, 224, 1), (150, 196)], (3, 2, 0))
    v.shape([(74, 152, 1), (62, 166), (72, 190), (100, 200), (128, 190), (138, 166), (126, 152, 1), (120, 172), (100, 182), (80, 172)], (3, 2, 0), K, 3)
    v.curve([(88, 194), (86, 214)], K, 5); v.curve([(88, 194), (86, 214)], W, 2.4); v.curve([(112, 194), (115, 210)], K, 5); v.curve([(112, 194), (115, 210)], W, 2.4)
    # ears
    v.ell(54, 104, 9, 13, SKIN['pip'][0], K, 3); v.ell(145, 104, 9, 13, SKIN['pip'][1], K, 3)
    f = [(x, y - 2 if y > 130 else y) for x, y in FACE]
    face(v, 'pip', mood, f)
    v.shape([(57, 76), (66, 90), (84, 82), (100, 92), (118, 82), (134, 92), (141, 78), (141, 66), (100, 50), (60, 60)], SKIN['pip'][1])
    eye(v, 78, 105, 37, 41, -1, 'pip', HAPPY if mood == COOL else mood, wink=False, lash=.8); eye(v, 122, 105, 37, 41, 1, 'pip', HAPPY if mood == COOL else mood, wink=mood == HAPPY, lash=.8)
    if mood == HAPPY: pass
    for x, y in ((66, 126), (72, 129), (62, 130), (128, 126), (134, 129), (124, 130)): v.ell(x, y, 1.5, 1.5, (2, 1, 0))
    v.curve([(99, 121), (102, 123)], SKIN['pip'][1], 2.6)
    mouth(v, 100, 133, HAPPY if mood == COOL else mood, 'pip', SKIN['pip'][1])
    # fringe in tufts
    v.shape([(100, 20), (62, 28), (46, 54), (44, 92, 1), (58, 76), (66, 94, 1), (76, 74), (90, 90, 1), (98, 72), (112, 92, 1), (118, 72), (134, 92, 1), (140, 74), (156, 92, 1), (154, 54), (138, 28)], hb, K, 3.5)
    v.shape([(126, 30), (150, 56), (153, 82), (142, 66), (132, 76), (128, 54)], hd)
    # goggles pushed up over the hair
    v.curve([(38, 60), (70, 40), (100, 35), (130, 40), (162, 60)], K, 15); v.curve([(38, 60), (70, 40), (100, 35), (130, 40), (162, 60)], (2, 1, 0), 9)
    for x, r in ((76, -.18), (124, .18)):
        v.ell(x, 42, 23, 18, (2, 2, 2), K, 3.2, r); v.ell(x, 42, 17, 12.5, (3, 1, 0), K, 2.4, r); v.ell(x + 2, 46, 12, 6, (3, 2, 0), None, 0, r)
        v.shape([(x - 12, 40), (x - 4, 32), (x + 2, 32), (x - 8, 44)], W)
    v.rrect(95, 36, 10, 9, 3, (2, 2, 2), K, 2.6)
    v.shape([(60, 24), (76, 12), (92, 14), (80, 18), (70, 26)], hl); 
    brow(v, 78, 80, 28, -1, HAPPY if mood == COOL else mood, hd, 5); brow(v, 122, 80, 28, 1, HAPPY if mood == COOL else mood, hd, 5)
    if mood == SHOCK: drop(v, 168, 74)

def onyx(v, mood):
    hb, hd, hl, hx = (2, 2, 3), (1, 1, 2), W, (1, 1, 1)
    b, s, l = SKIN['onyx']
    v.shape([(100, 14), (56, 22), (40, 56), (44, 96), (54, 112), (146, 112), (156, 96), (160, 56), (146, 24)], hd, K, 3.5)
    # broad shoulders, black coat with a high red lining
    v.shape([(78, 124), (76, 170), (124, 170), (122, 124)], b, K, 3); v.shape([(78, 142), (100, 156), (121, 140), (123, 166), (90, 164)], s)
    v.shape([(-14, 224, 1), (-4, 190), (30, 172), (72, 162), (100, 186), (128, 162), (170, 172), (204, 190), (214, 224, 1)], (1, 1, 2), K, 3.5)
    v.shape([(150, 170), (178, 176), (204, 194), (212, 224, 1), (160, 224, 1), (158, 194)], (0, 0, 1)); v.curve([(6, 198), (30, 182), (54, 176)], (2, 2, 3), 4)
    v.shape([(100, 224, 1), (62, 176), (50, 138, 1), (74, 152), (100, 194), (126, 152), (150, 138, 1), (138, 176)], (3, 0, 0), K, 3.5)
    v.shape([(100, 220, 1), (128, 172), (142, 148, 1), (138, 174)], (2, 0, 0))
    v.shape([(80, 172), (100, 192), (120, 172), (112, 206), (100, 214), (88, 206)], W, K, 2.6); v.poly([(94, 190), (106, 190), (103, 198), (106, 214), (100, 220), (94, 214), (97, 198)], (0, 0, 0))
    v.ell(56, 104, 8, 13, b, K, 3); v.ell(143, 104, 8, 13, s, K, 3); v.ell(55, 118, 4, 4, (3, 3, 0), K, 1.6)
    f = [(57, 78), (57, 108), (63, 128), (80, 146), (98, 152), (116, 146), (134, 128), (141, 108), (142, 78), (120, 52), (80, 52)]
    face(v, 'onyx', mood, f)
    v.shape([(57, 78), (72, 84), (94, 78), (120, 86), (141, 80), (141, 64), (100, 50), (60, 60)], s)
    eye(v, 78, 105, 34, 33, -1, 'onyx', mood, lash=.75, wink=mood == HAPPY); eye(v, 122, 105, 34, 33, 1, 'onyx', mood, lash=.75, wink=mood == HAPPY)
    v.curve([(100, 114), (104, 124), (99, 126)], s, 2.8)
    v.curve([(84, 112), (76, 122)], l, 2.4)
    mouth(v, 101, 135, mood, 'onyx', s)
    # silver hair, combed back with one lock over the forehead
    v.shape([(104, 6), (66, 10), (44, 34), (42, 74), (50, 96, 1), (58, 76), (70, 60), (96, 54), (84, 70), (88, 92, 1), (102, 74), (122, 58), (138, 72), (150, 96, 1), (158, 72), (156, 34), (138, 12)], hb, K, 3.5)
    v.shape([(130, 14), (154, 38), (156, 70), (150, 88, 1), (144, 66), (128, 52), (136, 34)], hd)
    v.shape([(56, 40), (70, 24), (92, 18), (112, 20), (98, 26), (92, 32, 1), (84, 28), (72, 40, 1), (66, 38), (56, 54, 1)], hl)
    v.curve([(74, 18), (58, 40), (54, 62)], hd, 2.2); v.curve([(112, 14), (112, 34), (96, 54)], hd, 2.2); v.curve([(130, 22), (134, 40), (124, 56)], (1, 1, 1), 2.2)
    brow(v, 78, 84, 30, -1, mood, hb, 5); brow(v, 122, 84, 30, 1, mood, hb, 5)
    if mood == SHOCK: drop(v, 36, 66)

CREW = [('vera', vera), ('pip', pip), ('onyx', onyx)]
