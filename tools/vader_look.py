"""VADER's look (0.11.0): one moulded near-black slab; every slider is a soft cavity with a slot in its floor and the blue
light UNDER the slot; caps and handles are the same material. Everything is drawn from masks (cairo) that are then lit as
a surface (numpy, OpenCV), at twice the size and shrunk.

Used by tools/vader_skin.py (the MPC pages: a picture per page and the moving parts as see-through strips over it) and by
tools/gen_desktop.py (the desktop window: the same pages without their words, which the window writes itself).
The font is Outfit (SIL OFL, art/fonts)."""
import functools
import math
import os

import cairocffi as cairo
import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

cv2.setNumThreads(1)
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FONT = os.path.join(ROOT, "art", "fonts", "Outfit-Regular.ttf")
K = 2                                 # drawn twice as large
BLUE = (58, 160, 255)
LIGHT, HOT = np.float32([42, 146, 255]), np.float32([176, 220, 255])
INK, CAP, WHITE = (236, 238, 240), (185, 190, 196), (255, 255, 255)


# ------------------------------------------------------------------------------------------------ words
@functools.lru_cache(None)
def font(px):
    return ImageFont.truetype(FONT, px)


def _walk(s, px, ls):
    """each letter's place, and the whole width: words are spaced apart whatever letters meet (no pairing over a space)"""
    f, x, out = font(px * 4), 0.0, []
    for w in s.split(" "):
        out += [(ch, x + f.getlength(w[:i]) / 4 + ls * i) for i, ch in enumerate(w)]
        x += f.getlength(w) / 4 + ls * len(w) + px * .26 + ls
    return out, x - px * .26 - ls


def text_w(s, px, ls=.4):
    return _walk(s, px, ls)[1]


def fit(s, w, px, lo=17):
    while px > lo and text_w(s, px) > w:
        px -= 1
    return px


def text_mask(size, x, y, s, px, anchor="l", ls=.4, k=K):
    """the word's mask on a (w, h) sheet drawn k times larger; y is its middle"""
    m = Image.new("L", (int(size[0] * k), int(size[1] * k)), 0)
    d, f, w = ImageDraw.Draw(m), font(int(round(px * k))), text_w(s, px, ls)
    x0 = x - (0 if anchor == "l" else w / 2 if anchor == "m" else w)
    y0 = (y + px * .35) * k                       # its base line: capitals stand .7 px high
    for ch, cx in _walk(s, px, ls)[0]:
        d.text(((x0 + cx) * k, y0), ch, font=f, fill=255, anchor="ls")
    return m


# ------------------------------------------------------------------------------------------------ the surface
def _blur(m, s):
    s *= K
    if s < 8 or min(m.shape) < 48:
        return cv2.GaussianBlur(m, (0, 0), s, borderType=cv2.BORDER_REPLICATE)
    h, w = m.shape
    q = cv2.resize(m, ((w + 3) // 4, (h + 3) // 4), interpolation=cv2.INTER_AREA)
    return cv2.resize(cv2.GaussianBlur(q, (0, 0), s / 4, borderType=cv2.BORDER_REPLICATE), (w, h), interpolation=cv2.INTER_CUBIC)


def _shift(m, dx, dy):
    return cv2.warpAffine(m, np.float32([[1, 0, dx * K], [0, 1, dy * K]]), (m.shape[1], m.shape[0]), borderMode=cv2.BORDER_REPLICATE)


def _bev(m, s):                        # the light comes from the top left
    g = _blur(m, s)
    return _shift(g, -.9, -1.2) - _shift(g, .9, 1.2)


class Sheet:
    """the masks of one picture: S slab, P plates (sunk), D dips (soft walls), Q slots, R caps, L light, T handles"""

    def __init__(self, w, h, page=False):
        self.w, self.h, self.page = w, h, page
        self.surf, self.ctx, self.words = {}, {}, []
        for n in "SPDQRLT":
            s = cairo.ImageSurface(cairo.FORMAT_A8, w * K, h * K)
            c = cairo.Context(s)
            c.scale(K, K)
            self.surf[n], self.ctx[n] = s, c

    def mask(self, n):
        s = self.surf[n]
        s.flush()
        return np.frombuffer(bytes(s.get_data()), np.uint8).reshape(self.h * K, s.get_stride())[:, :self.w * K].astype(np.float32) / 255

    # ---- shapes
    def rr(self, n, x, y, w, h, r):
        if w <= 0 or h <= 0:
            return
        c, r = self.ctx[n], min(r, w / 2, h / 2)
        c.new_sub_path()
        c.arc(x + w - r, y + r, r, -math.pi / 2, 0)
        c.arc(x + w - r, y + h - r, r, 0, math.pi / 2)
        c.arc(x + r, y + h - r, r, math.pi / 2, math.pi)
        c.arc(x + r, y + r, r, math.pi, 1.5 * math.pi)
        c.close_path()
        c.fill()

    def ring(self, n, x, y, w, h, g, lw):
        c = self.ctx[n]
        c.set_line_width(lw)
        x, y, w, h = x - g, y - g, w + 2 * g, h + 2 * g
        q = h / 2
        c.new_sub_path()
        c.arc(x + w - q, y + q, q, -math.pi / 2, math.pi / 2)
        c.arc(x + q, y + q, q, math.pi / 2, 1.5 * math.pi)
        c.close_path()
        c.stroke()

    # ---- parts
    def slot_h(self, x0, x1, y):
        self.rr("D", x0 - 7, y - 6.5, x1 - x0 + 14, 13, 6.5)
        self.rr("Q", x0 - 3.4, y - 3.1, x1 - x0 + 6.8, 6.2, 3.1)

    def light_h(self, x0, x1, y, f):
        if f > 0:
            self.rr("L", x0 - 2.8, y - 2.5, (x1 - x0) * f + 2.8, 5, 2.5)

    def slot_v(self, x, y0, y1):
        self.rr("D", x - 6.5, y0 - 7, 13, y1 - y0 + 14, 6.5)
        self.rr("Q", x - 3.1, y0 - 3.4, 6.2, y1 - y0 + 6.8, 3.1)

    def light_v(self, x, y0, y1, f):
        if f > 0:
            self.rr("L", x - 2.5, y1 - (y1 - y0) * f, 5, (y1 - y0) * f + 2.4, 2.2)

    def plate(self, x, y, w, h, r=99):
        self.rr("P", x, y, w, h, r)
        self.rr("D", x - 3, y - 3, w + 6, h + 6, min(r, h / 2) + 3)

    def cap(self, x, y, w, h, on=False):
        """a button in its box x, y, w, h: the cap, the channel round it, and the light in the channel"""
        x, y, w, h = x + 3, y + 3, w - 6, h - 6
        self.rr("R", x, y, w, h, h / 2)
        self.ring("D", x, y, w, h, 1.5, 8)
        self.ring("Q", x, y, w, h, 1.5, 3)
        if on:
            self.ring("L", x, y, w, h, 1.5, 2.6)

    def word(self, x, y, s, px, anchor="l", colour=INK, ls=.4, glow=0):
        self.words.append((x, y, s, px, anchor, colour, ls, glow))

    # ---- light it
    def render(self, base=None, deck=None, ghost=None, words=True):
        """the picture, w x h, float RGB 0..255"""
        hh, ww = self.h * K, self.w * K
        S, P, D, Q, R, L, T = (self.mask(n) for n in "SPDQRLT")
        yy, xx = np.mgrid[0:hh, 0:ww].astype(np.float32) / K
        rng = np.random.default_rng(3)
        n = rng.normal(0, 1, (hh, ww)).astype(np.float32)
        n = n * .5 + cv2.GaussianBlur(n, (0, 0), 1.2) * 1.1
        if base is None:               # the page: two soft lamps above it
            base = (19 + 20 * np.exp(-(((xx - 210) / 430) ** 2 + ((yy - 60) / 300) ** 2)) + 18 * np.exp(-(((xx - 1090) / 420) ** 2 + ((yy - 40) / 290) ** 2))
                    + 4 * np.exp(-(((xx - 640) / 300) ** 2 + ((yy - 90) / 160) ** 2)))
        else:
            base = np.full((hh, ww), base, np.float32)
        bay = np.zeros((hh, ww), np.float32)
        if deck is not None:           # the dark ground under the slab, with a trace of the orbit's grid
            bay = (np.clip((yy - deck) / 45, 0, 1) * (9.5 + 6 * np.exp(-(((xx - 640) / 420) ** 2 + ((yy - (deck + 135)) / 130) ** 2)))
                   + np.clip((64 - yy) / 64, 0, 1) * 5 + n * .3)
            if ghost is not None:
                g0 = 480 * K
                gi = cv2.GaussianBlur(cv2.resize(ghost, (ww, hh - g0)), (0, 0), 1.6)
                bay[g0:] += gi * .05 * np.clip((yy[g0:] - 500) / 110, 0, 1) ** 1.5
        V = base + n * .55 + 46 * np.clip(_bev(S, 1.2), -1, 1)
        V = V * (1 - .35 * _blur(1 - S, 5) * S)
        V *= 1 - .45 * np.clip(_blur(_shift(P, -1, -2), 4), 0, 1)
        lit = np.clip(_shift(P, .4, 1.1) - P, 0, 1)
        V += 17 * lit + 9 * np.clip(_blur(_shift(P, 2, 4), 4) - .1, 0, 1)
        V = V * S + (bay + lit * 30) * (1 - S) + np.clip(_shift(S, 0, 1.2) - S, 0, 1) * 24
        V = V * (1 - P) + P * 2
        dip, e = _blur(D, 2.2), np.clip(_bev(D, 2.6), -1, 1)
        wall = _blur(S, 1) * .55 + .45
        V = V * (1 - .42 * dip * (1 - P)) - e * 30 * wall * (1 - P)
        V = np.clip(V + 4 * np.clip(_blur(D, 3) - _blur(D, 1.2), 0, 1), 0, 255)
        q = _blur(Q, .5)
        V = V * (1 - q) + 2.5 * q
        if R.any():
            up = _blur(R, 7)
            d = np.clip(_shift(up, 0, 4.9) - _shift(up, 0, -4.9), -1, 1)
            cap = base * .55 + 17 - 9 * d + n * .4 + 34 * np.clip(_bev(R, 2.2), -1, 1)
            V = V * (1 - .45 * np.clip(_blur(_shift(R, 3.6, 5.7), 6) * 1.2, 0, 1))
            m = _blur(R, .45)
            V = np.clip(V * (1 - m) + np.clip(cap, 0, 255) * m, 0, 255)
        rgb = np.dstack([V] * 3)
        near = mid = None
        if L.any():
            lip = np.clip(_blur(_shift(Q, .5, 2.3), .95), 0, 1)     # the slot's upper lip shades the light under it
            core = np.clip(_blur(L, .6) * q * (.16 + .84 * lip), 0, 1)
            blk = 1 - np.clip(_blur(_shift(T, 0, 1), 1.4), 0, 1) * .6
            l_ = L * (1 - T)
            near, mid, far = _blur(l_, 2.6), _blur(l_, 6), _blur(l_, 15)
            alb = .35 + .65 * np.clip(V / 34, 0, 1.4)
            spill = (near * .8 * np.clip(1 - e * 1.2, .3, 2) + mid * .34 + far * .20) * alb
            I = (core * blk)[..., None]
            hot = np.clip(_blur(l_, 1.0) * lip * 1.25 - .35, 0, 1)[..., None] * .75
            rgb = rgb * (1 - I) + I * (LIGHT * (1 - hot) + HOT * hot)
            rgb += (spill * (1 - core))[..., None] * LIGHT * .62
        if T.any():
            rgb *= (1 - np.clip(_blur(_shift(T, 3, 5), 4) * 1.25, 0, 1) * .7)[..., None]
            up = _blur(T, 4)
            d = np.clip(_shift(up, 0, 3) - _shift(up, 0, -3), -1, 1)
            cap = np.dstack([np.clip(base * .5 + 33 - 22 * d + n * .4 + 44 * np.clip(_bev(T, 2.4), -1, 1), 0, 255)] * 3)
            if near is not None:
                cap += (near * .45 + mid * .2)[..., None] * LIGHT * .45
            m = _blur(T, .45)[..., None]
            rgb = rgb * (1 - m) + cap * m
        if words:
            for w_ in self.words:
                rgb = _put_word(rgb, (self.w, self.h), w_)
        return np.clip(rgb, 0, 255)

    def image(self, **kw):
        rgb = self.render(**kw)
        rgb = cv2.resize(rgb.astype(np.float32), (self.w, self.h), interpolation=cv2.INTER_AREA)
        return Image.fromarray(np.clip(np.round(rgb), 0, 255).astype(np.uint8))


def _put_word(rgb, size, w_):
    x, y, s, px, anchor, colour, ls, glow = w_
    tw = text_w(s, px, ls)
    x0 = x - (0 if anchor == "l" else tw / 2 if anchor == "m" else tw)
    pad = 14
    bx0, by0 = max(0, int(x0) - pad), max(0, int(y - px) - pad)
    bx1, by1 = min(size[0], int(x0 + tw) + pad + 1), min(size[1], int(y + px) + pad)
    if bx1 <= bx0 or by1 <= by0:
        return rgb
    m = np.asarray(text_mask((bx1 - bx0, by1 - by0), x0 - bx0, y - by0, s, px, "l", ls), np.float32) / 255
    part = rgb[by0 * K:by1 * K, bx0 * K:bx1 * K]
    if glow:
        g = (_blur(m, glow / 2) * .7)[..., None]
        part = part * (1 - g) + g * np.float32(BLUE)
    m = m[..., None]
    rgb[by0 * K:by1 * K, bx0 * K:bx1 * K] = part * (1 - m) + m * np.float32(colour)
    return rgb


def over(a, b, fade=None):
    """the see-through picture that turns picture a into picture b when laid over it (RGBA, uint8)"""
    d = b - a
    al = np.where(d > 0, d / np.maximum(255 - a, 1), -d / np.maximum(a, 1)).max(2)
    al = np.clip(al, 0, 1)
    al = np.where(np.abs(d).max(2) < 1.2, 0, al)
    al8 = np.ceil(al * 255)
    aa = np.maximum(al8, 1)[..., None] / 255
    col = np.clip((b - (1 - aa) * a) / aa, 0, 255)
    if fade is not None:
        al8 = al8 * fade
    return np.dstack([np.round(col), np.round(al8)]).astype(np.uint8)


def _half(x):
    return cv2.resize(x, (x.shape[1] // K, x.shape[0] // K), interpolation=cv2.INTER_AREA)


def _edge(w, h, fx, fy):
    """1 in the middle, falling to 0 on the outermost fx / fy pixels"""
    x, y = np.arange(w) + .5, np.arange(h) + .5
    s = lambda t: np.clip(t, 0, 1) ** .7
    ex = s(np.minimum(x, w - x) / fx) if fx else np.ones(w)
    ey = s(np.minimum(y, h - y) / fy) if fy else np.ones(h)
    return np.outer(ey, ex)


BASE = 27.0          # the slab's shade the strips are made on


def _strip(w, h, frames, fixed, moving, fx, fy, handle=True):
    """frames pictures of w x h, one under the other: what `moving(sheet, f)` adds over `fixed(sheet)`"""
    G = 24           # a margin, so the slab's own edge plays no part
    out = np.zeros((h * frames, w, 4), np.uint8)
    a = None
    for i in range(frames):
        sh = Sheet(w + 2 * G, h + 2 * G)
        sh.rr("S", -50, -50, w + 200, h + 200, 0)
        for c in sh.ctx.values():
            c.translate(G, G)
        fixed(sh)
        if a is None:
            a = _half(sh.render(base=BASE).astype(np.float32))[G:-G, G:-G]
        moving(sh, i / (frames - 1))
        b = _half(sh.render(base=BASE).astype(np.float32))[G:-G, G:-G]
        fr = over(a, b)
        fade = _edge(w, h, fx, fy)
        if handle:                       # the handle itself is solid, and never faded
            t = _half(sh.mask("T"))[G:-G, G:-G]
            fr = fr.astype(np.float32)
            fr[..., :3] = fr[..., :3] * (1 - t[..., None]) + b * t[..., None]
            fr[..., 3] = np.maximum(fr[..., 3], 255 * t)
            fr = fr.round().astype(np.uint8)
            t = cv2.dilate(_half(sh.mask("T"))[G:-G, G:-G], np.ones((3, 3), np.uint8))
            fade = np.maximum(fade, np.clip(t * 1.5, 0, 1))
        fr[..., 3] = np.round(fr[..., 3] * fade)
        fr[fr[..., 3] == 0] = 0
        out[i * h:(i + 1) * h] = fr
    return Image.fromarray(out, "RGBA")


def slider_strip(w, x0, x1, y, h, hr=8.5, frames=101):
    """a line control: the light and the handle, on a strip w x h; its slot runs x0..x1 at height y"""
    def mv(s, f):
        s.light_h(x0, x1, y, f)
        q = x0 + (x1 - x0) * f
        s.rr("T", q - hr, y - hr, 2 * hr, 2 * hr, hr)
    return _strip(w, h, frames, lambda s: s.slot_h(x0, x1, y), mv, 4, 4)


def light_strip(w, x0, x1, y, h, frames=101):
    """a meter or the readout line: the light alone"""
    return _strip(w, h, frames, lambda s: s.slot_h(x0, x1, y), lambda s, f: s.light_h(x0, x1, y, f), 3, 4, False)


def fader_strip(w, h, y0, y1, frames=101):
    x = w / 2

    def mv(s, f):
        s.light_v(x, y0, y1, f)
        q = y1 - (y1 - y0) * f
        s.rr("T", x - 13, q - 8, 26, 16, 8)
    return _strip(w, h, frames, lambda s: s.slot_v(x, y0, y1), mv, 4, 1)


def scroll_strip(w, h, th, frames=21):
    x = w / 2

    def mv(s, f):
        y = 3 + (h - 6 - th) * f
        s.rr("L", x - 2.5, y + 6, 5, th - 12, 2.2)
        s.rr("T", x - 10, y, 20, th, 10)
    return _strip(w, h, frames, lambda s: s.slot_v(x, 8, h - 8), mv, 3, 1)


@functools.lru_cache(None)
def _button_pair(w, h, pad):
    r = []
    for on in (False, True):
        G = 24
        s = Sheet(w + 2 * pad + 2 * G, h + 2 * pad + 2 * G)
        s.rr("S", -50, -50, w + 300, h + 300, 0)
        for c in s.ctx.values():
            c.translate(G + pad, G + pad)
        s.cap(0, 0, w, h, on)
        r.append(s.render(base=BASE).astype(np.float32)[G * K:-G * K, G * K:-G * K])
    return r


def button_light(w, h, label="", px=20, pad=3, fade=True):
    """a button when on: the light in its channel and the word lit, over a page that has the cap and the word"""
    a, b = _button_pair(w, h, pad)
    a, b = a.copy(), b.copy()
    W_, H_ = w + 2 * pad, h + 2 * pad
    if label:
        a = _put_word(a, (W_, H_), (W_ / 2, H_ / 2 + 1, label, px, "m", INK, .4, 0))
        b = _put_word(b, (W_, H_), (W_ / 2, H_ / 2 + 1, label, px, "m", WHITE, .4, 7))
    return Image.fromarray(over(_half(a), _half(b), _edge(W_, H_, pad + 1, pad + 1) if fade else None), "RGBA")


def panel(w, h, draw):
    """an open list: a raised piece of the same slab, with draw(sheet) on it; RGBA with its own shadowed edge"""
    s = Sheet(w, h)
    s.rr("S", 1, 1, w - 2, h - 2, 16)
    draw(s)
    rgb = _half(s.render(base=22.0).astype(np.float32))
    m = Image.new("L", (w * 4, h * 4), 0)
    ImageDraw.Draw(m).rounded_rectangle([0, 0, w * 4 - 1, h * 4 - 1], radius=68, fill=255)
    a = np.asarray(m.resize((w, h), Image.LANCZOS))
    rim = Image.new("L", (w * 4, h * 4), 0)      # a thin line of the accent round it, so the list stands off the page
    ImageDraw.Draw(rim).rounded_rectangle([2, 2, w * 4 - 3, h * 4 - 3], radius=66, outline=255, width=5)
    r = (np.asarray(rim.resize((w, h), Image.LANCZOS), np.float32) / 255 * .75)[..., None]
    rgb = rgb * (1 - r) + r * np.float32(BLUE)
    return Image.fromarray(np.dstack([np.round(np.clip(rgb, 0, 255)), a]).astype(np.uint8), "RGBA")


# ------------------------------------------------------------------------------------------------ the pages' slabs
# where the slab is parted (seams between the columns) and where each column ends; only through free space
SLABS = {"CORNERS": ([324, 640, 956], [466] * 4, 64), "ORBIT": ([428, 852], [462, 472, 462], 64), "IMAGE": ([324, 640, 956], [430] * 4, 172),
         "ARP": ([], [467], 0), "FX": ([324, 640, 964], [350, 320, 347, 320], 64), "MODE": ([324, 640, 956], [341] * 4, 164),
         "VOICES": ([324, 640, 956], [486] * 4, 64), "PLAY": ([428, 852], [462, 474, 462], 64), "TRAVEL": ([428, 852], [482, 488, 474], 64),
         "SAMPLES": ([324, 640, 956], [342] * 4, 64), "SCREEN": ([864], [628, 600], 64)}


def _slab_top(c):
    c.move_to(0, 0); c.line_to(162, 0); c.curve_to(176, 1, 180, 8, 181, 20); c.line_to(183, 42); c.curve_to(184, 53, 189, 57, 200, 57.5)
    c.line_to(600, 61); c.curve_to(625, 61.5, 636, 63, 640, 68); c.curve_to(644, 63, 655, 61.5, 680, 61); c.line_to(922, 57.5)
    c.curve_to(934, 57, 938, 53, 938.5, 44); c.line_to(940, 18); c.curve_to(940, 7, 946, 1, 958, 0); c.line_to(1280, 0)


def slab(sheet, page):
    """the page's slab and the lights in its seams; returns where the dark ground begins"""
    c = sheet.ctx["S"]
    _slab_top(c)
    if page == "MAIN":
        c.line_to(1280, 477)
        c.line_to(876, 475); c.curve_to(864, 474.6, 860, 468, 859.4, 450); c.curve_to(857.5, 380, 857, 240, 857, 160); c.curve_to(857, 120, 855, 100, 846, 88)
        c.curve_to(851, 104, 851.5, 120, 851, 150); c.line_to(849.5, 250); c.line_to(847, 400)
        c.line_to(433, 400); c.line_to(430.5, 250); c.line_to(429, 150); c.curve_to(428.5, 120, 429, 104, 434, 88); c.curve_to(425, 100, 423, 120, 423, 160)
        c.curve_to(423, 240, 422.6, 390, 420.6, 494); c.curve_to(420, 517, 416, 526, 402, 526); c.line_to(0, 528)
        c.close_path(); c.fill()
        for sg in (1, -1):
            f = lambda x: 640 + sg * (x - 640)
            yb = 500 if sg == 1 else 462
            for n, e in (("Q", .5), ("L", 0)):
                c = sheet.ctx[n]
                c.move_to(f(426.4), 150); c.curve_to(f(428.2 + e), 250, f(428.4 + e), 330, f(427.6 + e), 404)
                c.curve_to(f(426.6 + e), 440, f(425 + e), yb - 24, f(422.8), yb); c.curve_to(f(423.4 - e), yb - 60, f(424.6 - e), 300, f(426.4), 150)
                c.close_path(); c.fill()
        return 385
    xs, bot, top = SLABS[page]
    G, R = 4, 16
    ed = [0] + xs + [1280]
    for i in range(len(bot) - 1, -1, -1):
        l, r, b = ed[i], ed[i + 1], bot[i]
        if i == len(bot) - 1:
            c.line_to(1280, b)
        else:
            c.line_to(r - G, b - R); c.curve_to(r - G, b - 5, r - G - 5, b, r - G - R, b)
        if i:
            c.line_to(l + G + R, b); c.curve_to(l + G + 5, b, l + G, b - 5, l + G, b - R)
            t = top + 26
            c.curve_to(l + G, t + 150, l + 1.2, t + 50, l, t); c.curve_to(l - 1.2, t + 50, l - G, t + 150, l - G, bot[i - 1] - R)
        else:
            c.line_to(0, b)
    c.close_path(); c.fill()
    for i, x in enumerate(xs):
        y0, y1 = top + 62, min(bot[i], bot[i + 1]) + 4
        for n, e in (("Q", .5), ("L", 0)):
            c, m = sheet.ctx[n], (y0 + y1) / 2
            c.move_to(x, y0); c.curve_to(x + 1.6 + e, m - 30, x + 1.7 + e, m + 50, x, y1)
            c.curve_to(x - 1.7 - e, m + 50, x - 1.6 - e, m - 30, x, y0); c.close_path(); c.fill()
    return min(385, min(bot) - 30)


@functools.lru_cache(None)
def ghost():
    im = Image.open(os.path.join(ROOT, "art", "vader_logo_screen.png")).convert("L")
    return np.asarray(im, np.float32)[770:941]


LOGO = [((20, 20), (30.5, 40), (41, 20)), ((50, 40), (60.5, 20), (71, 40)), "D", ((126, 20), (109, 20), (109, 40), (126, 40)), ((109, 30), (123, 30)), "R", ((147, 32), (155, 40))]


def logo(w=176, h=60):
    """VADER as a bent neon tube (RGBA, w x h; twice the size inside)"""
    def tube(lw):
        s = cairo.ImageSurface(cairo.FORMAT_A8, w * K, h * K)
        c = cairo.Context(s)
        c.scale(K, K)
        c.set_line_width(lw); c.set_line_cap(cairo.LINE_CAP_ROUND); c.set_line_join(cairo.LINE_JOIN_ROUND)
        for p in LOGO:
            if p == "D":
                c.move_to(80, 20); c.line_to(88, 20); c.curve_to(95.3, 20, 99, 23.3, 99, 30); c.curve_to(99, 36.7, 95.3, 40, 88, 40); c.line_to(80, 40); c.close_path()
            elif p == "R":
                c.move_to(137, 40); c.line_to(137, 20); c.line_to(147, 20); c.curve_to(152.3, 20, 155, 22, 155, 26); c.curve_to(155, 30, 152.3, 32, 147, 32); c.line_to(137, 32)
            else:
                c.move_to(*p[0])
                for q in p[1:]:
                    c.line_to(*q)
            c.stroke()
        s.flush()
        return np.frombuffer(bytes(s.get_data()), np.uint8).reshape(h * K, s.get_stride())[:, :w * K].astype(np.float32) / 255
    a = np.zeros((h * K, w * K, 3), np.float32)
    al = np.zeros((h * K, w * K), np.float32)
    for m, col, k in ((_blur(tube(6), 6.5), BLUE, 1), (_blur(tube(4), 1.8), BLUE, 1), (tube(2.3), (234, 245, 255), 1)):
        m = np.clip(m * k, 0, 1)
        na = m + al * (1 - m)
        a = (m[..., None] * np.float32(col) + (al * (1 - m))[..., None] * a) / np.maximum(na, 1e-4)[..., None]
        al = na
    return a, al


def put(rgb, x, y, pic):
    """lay logo()'s picture on a render"""
    a, al = pic
    h, w = al.shape
    p = rgb[y * K:y * K + h, x * K:x * K + w]
    rgb[y * K:y * K + h, x * K:x * K + w] = p * (1 - al[..., None]) + a * al[..., None]


def finish(rgb):
    rgb = _half(rgb.astype(np.float32))
    return Image.fromarray(np.clip(np.round(rgb), 0, 255).astype(np.uint8))
