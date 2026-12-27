#!/usr/bin/env python3
"""VADER 0.11.1: the page marks (tools/vader_skin.py page_mark, src/overlay.c page_find): every page of the built skin, on a display
that lies or stands either way, with the picture where MPC puts it; no page where there is none."""
import ctypes
import glob
import os
import subprocess
import sys
import tempfile
import numpy as np
from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
so = os.path.join(tempfile.mkdtemp(), "page.so")
inc = ["-I" + os.path.join(ROOT, d) for d in ("src", "build", "src/zynth", "third_party/stb")]
subprocess.check_call(["gcc", "-O2", "-w", "-shared", "-fPIC", *inc, os.path.join(ROOT, "src", "overlay.c"), "-o", so, "-lm", "-lpthread"])
f = ctypes.CDLL(so).overlay_page_test
f.argtypes = [ctypes.c_void_p] + [ctypes.c_int] * 3


def look(rgb):
    a = np.zeros(rgb.shape[:2] + (4,), np.uint8)
    a[..., 0], a[..., 1], a[..., 2] = rgb[..., 2], rgb[..., 1], rgb[..., 0]
    a = np.ascontiguousarray(a)
    return f(a.ctypes.data, a.shape[1], a.shape[0], a.shape[1] * 4)


skin = glob.glob(os.path.join(ROOT, "build", "skin", "*", "Plugin Skins"))[0]
bad = n = 0
for p in range(11):
    bg = np.asarray(Image.open(os.path.join(skin, "vd_bg_%d.png" % p)).convert("RGB"))
    for lh, y in ((800, 86), (800, 60), (628, 0)):
        scr = np.full((lh, 1280, 3), 40, np.uint8)
        scr[y:y + 628] = bg
        for turn in range(4):
            n += 1
            got = look(np.rot90(scr, turn))
            if got != p:
                bad += 1
                print("FAIL page %d turned %d at %d: %d" % (p, turn, y, got))
if look(np.random.default_rng(1).integers(0, 256, (800, 1280, 3), np.uint8)) != -1 or look(np.zeros((1280, 800, 3), np.uint8)) != -1:
    bad += 1
    print("FAIL a page where there is none")
print("page_test: %d pictures, %d wrong" % (n, bad))
sys.exit(1 if bad else 0)
