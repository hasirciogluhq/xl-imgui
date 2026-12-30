# Tasks

Updated 2026-12-30. Stages are in [plan.md](plan.md).

## State

- The package is set up and on GitHub (`hasirciogluhq/xl-imgui`); CI passed on the last push.
- The first slice is on `main`: part of the draw list, the mouse part of `IO`, the xl-window
  backend, the Metal renderer, `examples/shapes.xl` and the parity test.
- Checked on macOS: `xl test` passes, the parity scene is bit for bit equal to C++ (173 lines), an offscreen Metal
  frame had the right colors at five pixels with API validation on, and the example ran 30 headless frames.

## Waiting for the owner

- Try `xl run examples/shapes.xl` with a real window and mouse.

## Next

0. Complete the Metal backend (in progress): textures, draw callbacks, pipeline cache.
1. Font atlas and text: stb truetype and rectpack, then textures in the draw list and in the Metal renderer.
2. The rest of the draw list: paths, rounding, lines, circles.
3. Stage 1 as far as the context needs it: math, hash, storage.
4. Context, input queue, ID, window, layout; then the button, which replaces the hand-made one of the example.

## Open

- The parity line in `ci.yml` has not run on Linux or Windows yet.
- The parity test covers one scene of the draw list and nothing of input or the renderer.
