#!/usr/bin/env bash
# Compares this library with Dear ImGui (imgui/) on the same scenes. Needs a C++ compiler.
# draw.golden is the output of the C++ side; CI compares the xlang side with it.
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

${CXX:-c++} -std=c++17 -O0 -ffp-contract=off -DIMGUI_DISABLE_SSE -Iimgui test/parity/draw.cpp \
  imgui/imgui.cpp imgui/imgui_draw.cpp imgui/imgui_tables.cpp imgui/imgui_widgets.cpp -o "$work/draw"
"$work/draw" >test/parity/draw.golden
xl run test/parity/draw.xl >"$work/draw.txt"
diff test/parity/draw.golden "$work/draw.txt"
echo "same: $(wc -l <test/parity/draw.golden | tr -d ' ') lines"
