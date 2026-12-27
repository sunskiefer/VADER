#!/usr/bin/env bash
# PLUG, end to end: the Force build's own ARM code (under qemu) serving, the desktop plugin's window plugged into it.
# What the Force has shows on the desktop; what is changed in the window lands on the Force; what changes on the Force
# shows on the desktop. Needs the Linux desktop build, an ARM skin_dump ($FORCE, e.g. "qemu-arm build/armsim/skin_dump"),
# Xvfb and xdotool. Leaves build/test/plug1.png and plug2.png.
set -euo pipefail
cd "$(dirname "$0")/.."
SO="${SO:-build/desktop/bin/VADER-vst2.so}"
mkdir -p build/test build/test/plugshapes
cp shapes/* build/test/plugshapes/
g++ -std=c++17 -O1 -o build/test/desktop_gui test/desktop_gui.cpp -ldl -lX11
VADER_WEB=1 VADER_BLOCKS=1000000 VADER_REALTIME=1 VADER_DATA=$PWD/build/test/plugshapes $FORCE 128 > /dev/null &
FPID=$!
trap 'kill $FPID 2>/dev/null || true' EXIT
export HOME="$(mktemp -d)" LIBGL_ALWAYS_SOFTWARE=1 SO
unset XDG_DATA_HOME
mkdir -p "$HOME/.local/share/VADER"; echo 127.0.0.1 > "$HOME/.local/share/VADER/force_address.txt"
sleep 4
xvfb-run -a -s "-screen 0 1600x1000x24 +extension GLX" bash -c '
  build/test/desktop_gui "$SO" 30 1280 668 > build/test/gui.log 2>&1 &
  G=$!
  sleep 3
  xdotool mousemove 612 68 click 1; sleep 4            # PLUG
  xdotool mousemove 800 15 click 1; sleep 1             # VOICES
  import -window root build/test/plug1.png
  xdotool mousemove 480 155 click 1; sleep 1            # corner B: its VOICE list
  xdotool mousemove 400 471 click 1; sleep 1.5          # PRO VPM, the first of the last row
  xdotool mousemove 448 617 click 1; sleep 0.3
  xdotool mousemove 448 617 mousedown 1 mousemove 460 617 mousemove 500 617 mouseup 1; sleep 1
  import -window root build/test/plug_mid.png
  python3 test/plug_side.py read > build/test/force_state.txt
  python3 test/plug_side.py set preset 125; sleep 2
  python3 test/plug_side.py set smp_en 0.4; sleep 2
  import -window root build/test/plug2.png
  kill $G 2>/dev/null; wait $G 2>/dev/null || true
'
grep -aE "^(b b_eng|b b_v|a b_eng|a b_v|a ._send|g preset)" build/test/force_state.txt || true
