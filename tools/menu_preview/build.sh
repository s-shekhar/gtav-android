#!/bin/bash
# Host-side checks of the menu (no game, no phone): the real menu_style.cpp, trainer_menu.cpp and trainer.cpp
# with Dear ImGui from rexglue-sdk/thirdparty.
#   tools/menu_preview/build.sh [OUT_DIR]        default OUT_DIR: build/menu_preview
#   OUT_DIR/preview W H PHONE(0|1) settings|trainer OUT.ppm [SCALE [open]]
#       rasterizes a page to a PPM, e.g. a Galaxy S25 Ultra: preview 3120 1440 1 trainer /tmp/t.ppm
#       (SCALE sets the menu scale by hand, for a tall virtual screen; any 7th argument opens every section)
#   OUT_DIR/navtest
#       presses Down / Up / Enter on a test window and prints what takes the focus
# Needs a C++20 compiler (CXX, default clang++).
set -euo pipefail
R="$(cd "$(dirname "$0")/../.." && pwd)"
HERE=$R/tools/menu_preview
IM=$R/rexglue-sdk/thirdparty/imgui
N=$R/gtav/src/native
S=$R/gtav/src
OUT=${1:-$R/build/menu_preview}
CXX=${CXX:-clang++}
[ -f "$IM/imgui.cpp" ] || { echo "no $IM (the rexglue-sdk checkout, see the README's Building from source)"; exit 1; }
mkdir -p "$OUT"
IMGUI=("$IM/imgui.cpp" "$IM/imgui_draw.cpp" "$IM/imgui_tables.cpp" "$IM/imgui_widgets.cpp")
"$CXX" -std=c++20 -O1 -I"$IM" -I"$N" -I"$S" "$HERE/preview.cpp" "$N/menu_style.cpp" "$N/trainer_menu.cpp" \
  "$S/trainer.cpp" "${IMGUI[@]}" -o "$OUT/preview"
"$CXX" -std=c++20 -O1 -I"$IM" -I"$N" "$HERE/navtest.cpp" "$N/menu_style.cpp" "${IMGUI[@]}" -o "$OUT/navtest"
echo "built $OUT/preview and $OUT/navtest"
