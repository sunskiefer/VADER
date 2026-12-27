#!/usr/bin/env bash
# PLUG's pages both ways on a stand-in display and touchscreen (CC, RUN and OUT let arm_sim-like callers build it for ARM)
set -euo pipefail
cd "$(dirname "$0")/.."
D=$(mktemp -d); trap 'rm -r "$D"' EXIT
python3 - "$D" <<'P'
import glob, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont
skin = glob.glob("build/skin/*/Plugin Skins")[0]
names = ["MAIN 1", "CORNER A", "ORBIT", "IMAGE", "ARP", "FX", "MODE", "VOICE A", "PLAY", "SPEED", "SAMPLE A"]
font = ImageFont.load_default(size=22)
for k in range(2):
    for p in range(12):
        im = Image.new("RGB", (1280, 800), (24, 24, 26)); d = ImageDraw.Draw(im)
        if p < 11: im.paste(Image.open(skin + "/vd_bg_%d.png" % p).convert("RGB"), (0, 86))
        n = 8 if k else 11; first = 0 if not k else (0 if p < 4 else 3 if p > 6 else p - 3); w = 1280 / n
        for i in range(n):
            q = first + i
            if q == p: d.rectangle((i * w, 716, (i + 1) * w - 2, 799), fill=(70, 74, 80))
            d.line((int((i + 1) * w) - 1, 714, int((i + 1) * w) - 1, 799), fill=(90, 90, 90))
            d.text((i * w + w / 2, 757), names[q], font=font, fill=(235, 235, 235), anchor="mm")
        a = np.rot90(np.asarray(im)); o = np.zeros(a.shape[:2] + (4,), np.uint8); o[..., :3] = a[..., ::-1]
        o.tofile("%s/%d_%d.raw" % (sys.argv[1], k, p))
P
W=""; for f in readlink open read write ioctl; do W="$W -Wl,--wrap=$f"; done
OUT="${OUT:-build/host/pageturn_test}"
${CC:-gcc} -O2 -w -D_GNU_SOURCE -Isrc -Ibuild -Isrc/zynth -Ithird_party/stb test/pageturn_test.c src/overlay.c $W -lm -lpthread -o "$OUT"
${RUN:-} "$OUT" "$D"
