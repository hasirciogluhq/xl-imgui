# Tasks

Updated 2026-12-30. Stages are in [plan.md](plan.md).

## State

- The package is on GitHub (`hasirciogluhq/xl-imgui`). CI is red since `d1014be`: the `shapes.xl` diff fails on Linux (see below).
- On `main`: part of the draw list, the mouse part of `IO`, the xl-window backend, the complete Metal renderer,
  the stb ports, the font system and text drawing with the embedded fonts, `examples/shapes.xl` and the tests.
- In the working tree, not committed yet: the rest of `ImDrawList` (paths, lines, rounding, circles, curves, concave
  fill, channels), `ImDrawData` and the ShadeVerts helpers, with `test/parity/shapes.*`.
- Checked on macOS: `xl test`, `test/parity/run.sh` (5 tests equal to C++, `shapes.xl` and `text.xl` also with
  `-O3`), `test/metal/renderer.xl` with Metal API validation, and the example for 300 headless frames.
- `shapes.xl` has not run on Linux or Windows. Expect CI to fail there: the trigonometry is `std/math` (see
  [differences.md](differences.md)), which differed from the golden file in 108 of its 449 lines when run on a Mac.
- release-please has opened the pull request for 0.1.0. It has not been merged: the plan puts 0.1.0 at stage 4.

## Waiting for the owner

- Try `xl run examples/shapes.xl` with a real window and mouse.

## Next

1. Make `sinF`, `cosF` and `acosF` give the bits of macOS on Linux and Windows (their C library, or a port of the
   algorithm). The render helpers of `imgui_draw.cpp`
   (`RenderArrow` and the rest) are not ported.
2. Stage 1 as far as the context needs it: math (hash and storage came with the fonts, `src/core/`).
3. Context, input queue, ID, window, layout; then the button, which replaces the hand-made one of the example. The
   context replaces `FontContext` (`src/core/fonts.xl`).

## Open

- The parity tests cover nothing of input.
- The Metal test runs by hand on a Mac; CI has no macOS job.
