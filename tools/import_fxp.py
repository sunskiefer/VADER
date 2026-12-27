#!/usr/bin/env python3
"""Imports desktop presets (.fxp) into presets/sunskiefer/*.vader: the saved sound as text, with only the file NAME of a
loaded shape (never the folder it was in: that holds the computer's user name).

    python3 tools/import_fxp.py <folder of .fxp> presets/sunskiefer"""
import glob, os, re, sys
src, dst = sys.argv[1], sys.argv[2]
os.makedirs(dst, exist_ok=True)
SHIPPED = set(os.listdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "shapes")))
SAMPLES = len([f for f in os.listdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Samples")) if f.endswith(".wav")])
n = 0
for f in sorted(glob.glob(os.path.join(src, "*.fxp"))):
    b = open(f, "rb").read()
    assert b[:4] == b"CcnK" and b[8:12] == b"FPCh", f
    txt = b[60:].decode("latin1")
    i = txt.index("VADER 1\n")
    out = []
    for line in re.split(r"[\0]", txt[i:])[0].split("\n"):
        m = re.match(r"^(user|image) (.*)$", line)
        if m:
            name = re.split(r"[/\\]", m.group(2))[-1]
            if name in SHIPPED:
                out.append("%s %s" % (m.group(1), name))
            continue
        m = re.match(r"^g smp_[abcd] (\d+)$", line)
        if m and int(m.group(1)) > SAMPLES:   # a number past the shipped samples: when these were saved the corner's VOICE played then (since 0.10.7 it would be silent)
            line = line.rsplit(" ", 1)[0] + " 0"
        if line == "VADER 1" or re.match(r"^[abg] [a-z0-9_]+ -?[0-9.e+-]+$", line) or re.match(r"^v[01] \d+ \d+ \d+ -?[0-9.e+-]+$", line):
            out.append(line)
        elif line:
            sys.exit("%s: a line I don't know: %r" % (f, line[:60]))
    open(os.path.join(dst, os.path.splitext(os.path.basename(f))[0] + ".vader"), "w").write("\n".join(out) + "\n")
    n += 1
print("import_fxp: %d presets" % n)
