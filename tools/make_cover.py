# SPDX-License-Identifier: GPL-3.0-or-later
"""Cover for the README and the GitHub social preview (1280x640): the cup from tools/make_icon.py
beside the name and the tagline, in a dim room lit by one lamp, the mood of the console's menus.
Original artwork; font: Archivo (SIL OFL). Needs numpy and Pillow.
usage: make_cover.py [out dir] [--font Archivo.ttf]   writes cover-dark.png and cover-light.png"""
import os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
from make_icon import inside

FONT = os.path.expanduser('~/Library/Fonts/Archivo[wdth,wght].ttf')
W, H, SS = 1280, 640, 2                       # drawn at 2x, then reduced
NAME, TAG = 'Rest Reminder', 'A gentle break reminder for PS5.'
X0, Y0, X1, Y1 = 48, 40, 202, 196             # the cup's bounds in make_icon.py's units
UNIT = 1.5 * SS                               # pixels per unit

w, h = W * SS, H * SS


def shape():                                  # coverage of the whole cup, 2x2 samples per pixel
    mw, mh = round((X1 - X0) * UNIT), round((Y1 - Y0) * UNIT)
    a = np.array([[sum(inside(X0 + (x + i) / UNIT, Y0 + (y + j) / UNIT) for i in (.25, .75) for j in (.25, .75)) / 4
                   for x in range(mw)] for y in range(mh)], np.float32)
    return a


def over(dst, col, a):
    a = a[..., None]
    return dst * (1 - a) + col * a


def blur(a, r):
    return np.asarray(Image.fromarray((a * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(r)),
                      np.float32) / 255


def font(size, wght):
    f = ImageFont.truetype(FONT, size)
    try:
        f.set_variation_by_axes([wght, 100])
    except Exception:
        pass
    return f


def backdrop(light):
    """A dim room: a warm lamp shining down from the top left, a cool pool of light on the floor, and
    dark blue towards the right."""
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    x, y = x / h, y / h                       # in picture heights: x runs from 0 to 2
    c = lambda *v: np.array(v, np.float32)
    if light: near, far, warm, cool, k = c(232, 231, 233), c(212, 217, 230), c(255, 246, 238), c(250, 253, 255), 1.0
    else: near, far, warm, cool, k = c(38, 37, 41), c(11, 13, 25), c(196, 164, 146), c(104, 118, 126), 0.62
    t = np.clip((x + 0.25 * y - 0.35) / 1.5, 0, 1)
    img = over(np.broadcast_to(near, (h, w, 3)), far, t * t * (3 - 2 * t))

    lx, ly = 0.34, -0.16                      # the lamp, just above the picture
    dx, dy = x - lx, y - ly
    dist, ang = np.hypot(dx, dy), np.arctan2(dx, dy)
    cone = np.exp(-(ang / 0.42) ** 2) + 0.35 * np.exp(-((ang - 0.75) / 0.22) ** 2)
    rays = 1 + 0.10 * np.sin(ang * 23 + 1) + 0.07 * np.sin(ang * 41 + 2)
    img = over(img, warm, np.clip(cone * rays * np.exp(-dist / 0.42) * 1.25 * k, 0, 1))
    pool = np.exp(-((x - 0.42) / 0.62) ** 2 - ((y - 0.93) / 0.13) ** 2)
    img = over(img, cool, pool * (0.75 if light else 0.42))
    grain = np.random.default_rng(5).normal(0, 1.6, (h, w, 1)).astype(np.float32)
    return img + grain                        # keeps the slow gradients from banding


def cover(light, cup):
    img = backdrop(light)
    fg = np.array((22, 22, 26) if light else (246, 246, 248), np.float32)
    sub = (92, 92, 102) if light else (168, 168, 176)

    fname, ftag = font(104 * SS, 640), font(30 * SS, 400)
    d = ImageDraw.Draw(Image.new('L', (1, 1)))
    nl, nt, nr, nb = d.textbbox((0, 0), NAME, font=fname)
    tl, tt, tr, tb = d.textbbox((0, 0), TAG, font=ftag)
    mh, mw = cup.shape
    gap = 64 * SS
    ox, oy = round((w - (mw + gap + max(nr - nl, tr - tl))) / 2), round((h - mh) / 2)

    mark = np.zeros((h, w), np.float32)
    mark[oy:oy + mh, ox:ox + mw] = cup
    img = over(img, np.zeros(3, np.float32), blur(np.roll(mark, 6 * SS, 0), 13 * SS) * (0.18 if light else 0.45) * (1 - mark))
    img = over(img, fg, mark)

    out = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8))
    dr = ImageDraw.Draw(out)
    tx = ox + mw + gap
    ty = (h - ((nb - nt) + 34 * SS + (tb - tt))) / 2
    dr.text((tx - nl, ty - nt), NAME, font=fname, fill=tuple(int(c) for c in fg))
    dr.text((tx - tl + 4 * SS, ty + (nb - nt) + 34 * SS - tt), TAG, font=ftag, fill=sub)
    return out.resize((W, H), Image.LANCZOS)


if __name__ == '__main__':
    args = sys.argv[1:]
    if '--font' in args:
        i = args.index('--font'); FONT = args[i + 1]; del args[i:i + 2]
    outdir = args[0] if args else 'docs'
    os.makedirs(outdir, exist_ok=True)
    cup = shape()
    for light in (False, True):
        cover(light, cup).save(os.path.join(outdir, 'cover-light.png' if light else 'cover-dark.png'), optimize=True)
