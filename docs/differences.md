# Differences from Dear ImGui

What is not yet 1:1. Remove an entry when it is closed; add one with every shortcut taken.

## Names

xlang has modules, so the prefixes are dropped: `ImVec2` is `Vec2`, `ImDrawList` is `DrawList`, `ImDrawData` is
`DrawData`, `ImGuiIO` is `IO`, `IM_COL32` is `col32`.

## Input (`src/core/io.xl`)

- The event queue is in `IO`. The original keeps it in `ImGuiContext`, which does not exist yet.
- `updateInputEvents` only holds back a second change of the same button. `UpdateInputEvents` (`imgui.cpp`) also
  trickles on position, wheel and key events.
- No filtering of duplicate events, no Ctrl+click as right click on macOS, no `AppAcceptingEvents`, no mouse source.
- Only mouse and focus events: no keys, no characters.
- Applied events are removed from the front one by one (slow with a long queue).

## Draw list (`src/draw/list.xl`, `data.xl`)

- Ported: rectangles without rounding, multi-color rectangles, filled triangles, anti-aliased convex polygons, clip
  rectangles.
- Missing: textures, draw callbacks, the channel splitter, paths, rounding, lines, circles, curves, text.
- `_CmdHeader` is three fields instead of a struct.
- No asserts, among them the 64K vertex limit of 16-bit indices.
- `primReserve` pushes the elements one by one and the temporary buffer is refilled for every polygon (slow).
- `DrawData` has no `valid`, `frameCount` or `textures`, and the caller sets the display fields itself.
- `sqrtF` uses `std/math` `sqrt`, a Newton iteration in `f64`. It matched on the tested input, but it is not proven to
  round like `sqrtf`, and it is slow.

## xl-window backend (`src/backends/xlwindow`)

- No keyboard, text input, IME, cursor shapes, clipboard or gamepads.
- `displayFramebufferScale` is the scale factor of the window.
- The wheel values are those of `imgui_impl_osx`, but a scroll event with the phase `Cancelled` is not skipped.

## Metal renderer (`src/backends/metal`)

- No `ImTextureData`: every command samples one white texel.
- No draw callbacks, and no nearest sampler.
- One pipeline, for the pixel format given at creation: no cache per framebuffer, no multisampling, depth or stencil.
- A buffer is free again when its command buffer reports `completed`; the original uses a completion handler. Unused
  buffers are released after 120 frames, not after one second.
- The API is a `Renderer` class, not the `ImGui_ImplMetal_*` functions.

## Example (`examples/shapes.xl`)

The button, the click counter and the slider are written by hand. They are not widgets and go away with the core.
The Metal setup (device, layer, render pass) is in the example, as in the `main.mm` of the original examples.
