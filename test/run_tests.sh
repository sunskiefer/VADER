#!/usr/bin/env bash
# Offline tests: the engine on its own (test/engine_test.c) and the framework's host test (the VST2 wrapper around the
# engine, as MPC drives it), both under valgrind (NOVG=1 to skip it).
set -euo pipefail
cd "$(dirname "$0")/.."
. ./build_srcs.sh
bash test/build_host.sh
CC="${CC:-clang}"
OBJS=$(cat build/host/objs.txt)
ENG=$(echo $OBJS | tr ' ' '\n' | grep -v vst2_wrap | tr '\n' ' ')
$CC -O1 -g -w -Ibuild third_party/mpc-vst-plugins/tools/host_test.c $OBJS -lm -lpthread -ldl -lstdc++ -o build/host/host_test
$CC -O1 -g -w -std=gnu11 -Ibuild -Ithird_party/mpc-vst-plugins/wrapper $INCS test/engine_test.c $ENG -lm -lpthread -ldl -lstdc++ -o build/host/engine_test
$CC -O1 -g -w -std=gnu11 -Ibuild -Ithird_party/mpc-vst-plugins/wrapper $INCS test/corner_env_test.c $OBJS -lm -lpthread -ldl -lstdc++ -o build/host/corner_env_test
VG="valgrind -q --error-exitcode=9"
export VADER_SLOW=1   # the engine test skips its timing check under valgrind
[ "${NOVG:-}" ] && VG="" && unset VADER_SLOW
$VG build/host/host_test
$VG build/host/engine_test
build/host/corner_env_test
# 0.10.0: the host's load-time nudge of parameter 0 must not touch the corners
$CC -O1 -g -w -Ibuild test/nudge_test.c $OBJS -lm -lpthread -ldl -lstdc++ -o build/host/nudge_test
$VG build/host/nudge_test
# 0.10.7: MY PRESETS come back with the file they were saved with (a picture, a shape file, or none)
$CC -O1 -g -w -std=gnu11 -Ibuild -Ithird_party/mpc-vst-plugins/wrapper $INCS test/preset_file_test.c $ENG -lm -lpthread -ldl -lstdc++ -o build/host/preset_file_test
$VG build/host/preset_file_test
# 0.11.0: every factory preset against its own file, the PRO voices
$CC -O1 -g -w -std=gnu11 -Ibuild -Ithird_party/mpc-vst-plugins/wrapper $INCS test/pro_test.c $ENG -lm -lpthread -ldl -lstdc++ -o build/host/pro_test
build/host/pro_test
$CC -O1 -g -w -std=gnu11 -Ibuild -Ithird_party/mpc-vst-plugins/wrapper $INCS test/skin_dump.c $ENG -lm -lpthread -ldl -lstdc++ -o build/host/skin_dump
# 0.11.1: files by name, folders, a preset change without a tail, the page marks
$CC -O1 -g -w -std=gnu11 -Ibuild -Ithird_party/mpc-vst-plugins/wrapper $INCS test/names_test.c $ENG -lm -lpthread -ldl -lstdc++ -o build/host/names_test
$VG build/host/names_test
$CC -O1 -g -w -std=gnu11 -Ibuild test/wheel_test.c $OBJS -lm -lpthread -ldl -lstdc++ -o build/host/wheel_test
build/host/wheel_test
# the page test reads the built skin: draw it here when the build has not run yet (as on GitHub, where the tests come first)
NAME="L'Cronx - VST - VADER"
if [ ! -f "build/skin/$NAME/Plugin Skins/vd_bg_0.png" ]; then
  MPC_VST="${MPC_VST:-$PWD/third_party/mpc-vst-plugins}"
  mkdir -p build/tools
  python3 tools/vader_skin.py --layout
  [ -x build/tools/shadow_art ] || gcc -O2 -w -I"$MPC_VST/tools/vendor/force-shadow/tools" -x c -o build/tools/shadow_art "$MPC_VST/tools/shadow_art.c" -lm
  SHADOW_ART="$PWD/build/tools/shadow_art" python3 "$MPC_VST/tools/gen_vst.py" vst.json > /dev/null 2>&1 || true
  gcc -O1 -w -std=gnu11 -Isrc -o build/tools/shape_dump tools/shape_dump.c src/shape.c -lm
  python3 tools/vader_skin.py "build/skin/$NAME/Plugin Skins"
fi
python3 test/page_test.py
python3 test/web_test.py
python3 test/mirror_test.py
# 0.11.2: PLUG's pages both ways, through a stand-in display and touchscreen
bash test/pageturn_test.sh
