# Tasks

Updated 2026-12-30. Stages are in [plan.md](plan.md).

## State

- The package is on GitHub (`hasirciogluhq/xl-imgui`). CI passes on Linux and Windows, the parity check included.
- On `main`: part of the draw list, the mouse part of `IO`, the xl-window backend, the complete Metal renderer,
  `examples/shapes.xl` and the tests.
- Checked on macOS: `xl test`, `test/parity/run.sh` (229 lines equal to C++), `test/metal/renderer.xl` with Metal API
  validation, and the example for 300 headless frames.
- release-please has opened the pull request for 0.1.0. It has not been merged: the plan puts 0.1.0 at stage 4.

## Waiting for the owner

- Try `xl run examples/shapes.xl` with a real window and mouse.

## Next

1. Font atlas and text: the stb ports are done (`src/stb/`, parity tested); next `ImFontAtlas`, `ImFontBaked`,
   `ImFont` and text in the draw list, drawn with the textures the renderer already takes.
2. The rest of the draw list: paths, rounding, lines, circles.
3. Stage 1 as far as the context needs it: math, hash, storage.
4. Context, input queue, ID, window, layout; then the button, which replaces the hand-made one of the example.

## Open

- The parity test covers one scene of the draw list and nothing of input.
- The Metal test runs by hand on a Mac; CI has no macOS job.
