#!/usr/bin/env bash
# Compares this library with Dear ImGui (imgui/) on the same scenes. Needs a C++ compiler.
# A .golden file is the output of the C++ side; CI compares the xlang side with it.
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

${CXX:-c++} -std=c++17 -O0 -ffp-contract=off -DIMGUI_DISABLE_SSE -Iimgui test/parity/shapes.cpp \
  imgui/imgui.cpp imgui/imgui_draw.cpp imgui/imgui_tables.cpp imgui/imgui_widgets.cpp -o "$work/shapes"
"$work/shapes" >test/parity/shapes.golden
xl run test/parity/shapes.xl >"$work/shapes.txt"
diff test/parity/shapes.golden "$work/shapes.txt"
echo "same: $(wc -l <test/parity/shapes.golden | tr -d ' ') lines"

${CXX:-c++} -std=c++17 -O0 -ffp-contract=off -DIMGUI_DISABLE_SSE -Iimgui test/parity/rectpack.cpp -o "$work/rectpack"
"$work/rectpack" >test/parity/rectpack.golden
xl run test/parity/rectpack.xl >"$work/rectpack.txt"
diff test/parity/rectpack.golden "$work/rectpack.txt"
echo "same: $(wc -l <test/parity/rectpack.golden | tr -d ' ') lines"

${CXX:-c++} -std=c++17 -O0 -ffp-contract=off -DIMGUI_DISABLE_SSE -Iimgui test/parity/truetype.cpp \
  imgui/imgui.cpp imgui/imgui_draw.cpp imgui/imgui_tables.cpp imgui/imgui_widgets.cpp -o "$work/truetype"
"$work/truetype" >test/parity/truetype.golden
xl run test/parity/truetype.xl >"$work/truetype.txt"
diff test/parity/truetype.golden "$work/truetype.txt"
echo "same: $(wc -l <test/parity/truetype.golden | tr -d ' ') lines"

${CXX:-c++} -std=c++17 -O0 -ffp-contract=off -DIMGUI_DISABLE_SSE -Iimgui test/parity/text.cpp \
  imgui/imgui.cpp imgui/imgui_draw.cpp imgui/imgui_tables.cpp imgui/imgui_widgets.cpp -o "$work/text"
"$work/text" >test/parity/text.golden
xl run test/parity/text.xl >"$work/text.txt"
diff test/parity/text.golden "$work/text.txt"
echo "same: $(wc -l <test/parity/text.golden | tr -d ' ') lines"
