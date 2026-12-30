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

## Draw list (`src/draw/list.xl`, `data.xl`, `texture.xl`)

- Ported: rectangles without rounding, multi-color rectangles, filled triangles, anti-aliased convex polygons, images,
  clip rectangles, the texture stack and draw callbacks.
- Missing: the channel splitter, paths, rounding, lines, circles, curves, text, `_TryMergeDrawCmds`, `_SetTexture`.
- `_CmdHeader` is three fields instead of a struct.
- No asserts for the 64K vertex limit of 16-bit indices or for the clip rectangle.
- `primReserve` pushes the elements one by one and the temporary buffer is refilled for every polygon (slow).
- `DrawData` has no `valid` or `frameCount`, and the caller sets the display fields and `textures` itself.
- `TextureData` keeps its pixels and updates in vectors. Nothing queues updates or counts unused frames yet: that is
  the work of the font atlas and the context.
- `PlatformIO` has the renderer part only, without `DrawCallback_SetSamplerFromTex` (the Metal backend has none).
- `sqrtF` uses `std/math` `sqrt`, a Newton iteration in `f64`. It matched on the tested input, but it is not proven to
  round like `sqrtf`, and it is slow.

## Rectangle packing (`src/stb/rectpack.xl`)

- `stbrp_setup_heuristic` is not ported, as ImGui does not call it.
- Pointer and count pairs are slices, and `packRects` returns `bool`.
- As in C, a `Context` points into itself and into its nodes: neither may move while in use.

## TrueType (`src/stb/truetype*.xl`)

- Only what `imgui_draw.cpp` calls: no rasterizer version 1, kerning, SDF, SVG, baking or packing, and no
  `ScaleForMappingEmToPixels`.
- Out parameters are tuples or `GlyphBox`; shapes are a `Vec<Vertex>`.
- `makeGlyphBitmapSubpixelPrefilter` panics for an oversampling above 8.
- As the original, it does not check bounds: a broken font file can read past its end, and a composite glyph that
  contains itself overflows the stack. Load trusted fonts only.

## xl-window backend (`src/backends/xlwindow`)

- No keyboard, text input, IME, cursor shapes, clipboard or gamepads.
- `displayFramebufferScale` is the scale factor of the window.
- The wheel values are those of `imgui_impl_osx`, but a scroll event with the phase `Cancelled` is not skipped.

## Metal renderer (`src/backends/metal`)

It does what `imgui_impl_metal` does. What differs:

- A buffer is free again when its command buffer reports `completed`; the original uses a completion handler.
- `init` takes `IO` and `PlatformIO`, since there is no context. The API is a `Renderer` class, not the
  `ImGui_ImplMetal_*` functions.
- The pipeline cache is searched one by one instead of by hash.
- A frame of callbacks only gets a 4 byte buffer, as Metal refuses an empty one.

## Example (`examples/shapes.xl`)

It makes its own white texture for the shapes; with the context it comes from the font atlas.
The button, the click counter and the slider are written by hand. They are not widgets and go away with the core.
The Metal setup (device, layer, render pass) is in the example, as in the `main.mm` of the original examples.
