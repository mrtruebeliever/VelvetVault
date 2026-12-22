"""Smooth vector shapes (pycairo) that end up as pictures in the 64 Pebble colours."""
import cairo, math
import numpy as np
from art import Canvas

class Vec:
    def __init__(s, w, h, scale=1.0, ox=0.0, oy=0.0, rot=0.0):
        s.w, s.h = w, h
        s.sf = cairo.ImageSurface(cairo.FORMAT_ARGB32, w, h); s.c = cairo.Context(s.sf)
        s.c.set_antialias(cairo.ANTIALIAS_BEST); s.c.set_line_join(cairo.LINE_JOIN_ROUND); s.c.set_line_cap(cairo.LINE_CAP_ROUND)
        s.c.translate(ox, oy); s.c.scale(scale, scale); s.c.rotate(rot)
    def col(s, k): s.c.set_source_rgba(k[0] / 3, k[1] / 3, k[2] / 3, 1)
    def path(s, pts, closed=True, t=.5):
        """Catmull-Rom through the points; a third value 1 makes a point a sharp corner."""
        n = len(pts); P = [(p[0], p[1]) for p in pts]; K = [len(p) > 2 and p[2] for p in pts]
        def tan(i, side):
            a, b = P[(i - 1) % n], P[(i + 1) % n]
            if not closed and i == 0: a = P[0]
            if not closed and i == n - 1: b = P[-1]
            if K[i]: a, b = (P[i], b) if side else (a, P[i])
            return ((b[0] - a[0]) * t, (b[1] - a[1]) * t)
        s.c.new_path(); s.c.move_to(*P[0])
        for i in range(n if closed else n - 1):
            j = (i + 1) % n; u, v = tan(i, 1), tan(j, 0); l = math.dist(P[i], P[j])
            def lim(q, k=.9): m = math.hypot(*q) or 1; f = min(1, l * k / m); return q[0] * f, q[1] * f
            u, v = lim(u), lim(v)
            s.c.curve_to(P[i][0] + u[0] / 1.8, P[i][1] + u[1] / 1.8, P[j][0] - v[0] / 1.8, P[j][1] - v[1] / 1.8, *P[j])
        if closed: s.c.close_path()
    def shape(s, pts, fill=None, line=None, lw=2.0, closed=True, t=.5):
        s.path(pts, closed, t)
        if fill is not None: s.col(fill); s.c.fill_preserve() if line is not None else s.c.fill()
        if line is not None: s.col(line); s.c.set_line_width(lw); s.c.stroke()
    def poly(s, pts, fill=None, line=None, lw=2.0): s.shape([(x, y, 1) for x, y in pts], fill, line, lw)
    def curve(s, pts, line, lw=2.0): s.shape(pts, None, line, lw, False)
    def ell(s, x, y, rx, ry=None, fill=None, line=None, lw=2.0, rot=0.0):
        s.c.save(); s.c.translate(x, y); s.c.rotate(rot); s.c.scale(rx, ry or rx); s.c.new_path(); s.c.arc(0, 0, 1, 0, 2 * math.pi); s.c.restore()
        if fill is not None: s.col(fill); s.c.fill_preserve() if line is not None else s.c.fill()
        if line is not None: s.col(line); s.c.set_line_width(lw); s.c.stroke()
        s.c.new_path()
    def rrect(s, x, y, w, h, r, fill=None, line=None, lw=2.0):
        c = s.c; c.new_path(); q = math.pi / 2
        for cx, cy, a in ((x + w - r, y + r, -q), (x + w - r, y + h - r, 0), (x + r, y + h - r, q), (x + r, y + r, 2 * q)): c.arc(cx, cy, r, a, a + q)
        c.close_path()
        if fill is not None: s.col(fill); c.fill_preserve() if line is not None else c.fill()
        if line is not None: s.col(line); c.set_line_width(lw); c.stroke()
        c.new_path()
    def clip(s, pts=None):
        s.c.save()
        if pts: s.path(pts); s.c.clip()
    def clip_ell(s, x, y, rx, ry): s.c.save(); s.c.save(); s.c.translate(x, y); s.c.scale(rx, ry); s.c.new_path(); s.c.arc(0, 0, 1, 0, 2 * math.pi); s.c.restore(); s.c.clip()
    def unclip(s): s.c.restore()
    def canvas(s, edge=.5):
        """To a Canvas: every channel to the nearest of its four steps."""
        s.sf.flush(); a = np.ndarray((s.h, s.w, 4), np.uint8, s.sf.get_data(), 0, (s.h, s.sf.get_stride(), 4)[1:2] + (4, 1)).astype(float)
        al = a[..., 3:4] / 255; rgb = np.where(al > 0, a[..., 2::-1] / np.maximum(al, 1e-6), 0) / 85
        k = Canvas(s.w, s.h, clear=True); k.im = np.clip(np.round(rgb), 0, 3).astype(int); k.a = al[..., 0] >= edge; k.im[~k.a] = 0
        return k
