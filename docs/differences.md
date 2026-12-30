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
  text, clip rectangles, the texture stack and draw callbacks.
- Missing: the channel splitter, paths, rounding, lines, circles, curves, `_TryMergeDrawCmds`, the render helpers
  (`RenderArrow` and the rest). The atlas bakes the anti-aliased lines and round corners, but nothing draws with them
  yet, and `DrawListSharedData` has no circle or curve fields.
- `_CmdHeader` is three fields instead of a struct.
- No asserts for the 64K vertex limit of 16-bit indices or for the clip rectangle.
- `primReserve` pushes the elements one by one and the temporary buffer is refilled for every polygon (slow).
- `DrawData` has no `valid` or `frameCount`, and the caller sets the display fields and `textures` itself.
- `TextureData` keeps its pixels and updates in vectors. No `ImTextureDataGetStatusName` or `GetFormatName`, and no
  log of the texture requests.
- `PlatformIO` has the renderer part only, without `DrawCallback_SetSamplerFromTex` (the Metal backend has none).
- `sqrtF` uses `std/math` `sqrt`, a Newton iteration in `f64`. It matched on the tested input, but it is not proven to
  round like `sqrtf`, and it is slow.

## Rectangle packing (`src/stb/rectpack.xl`)

- `stbrp_setup_heuristic` is not ported, as ImGui does not call it.
- Pointer and count pairs are slices, and `packRects` returns `bool`.
- As in C, a `Context` points into itself and into its nodes: neither may move while in use.

## Fonts and text (`src/draw/font*.xl`, `src/core/fonts.xl`)

- There is no context. `FontContext` stands in for it: one atlas, one `DrawListSharedData`, the font stack and the
  textures of each frame. It has no `FontScaleMain`, `FontScaleDpi` or window scale, no `UserTextures`, and no check
  that the atlas changes inside a frame. The program sets the pixel density and `FontContext.drawList` itself.
- Removing a font updates the draw list data only: `FontContext.fontDefault` and its font stack keep the old pointer.
- `fontAtlasHeuristicShouldUseDefaultVectorFont` is always true, as in the original without a context. With a context
  the original takes ProggyClean when the text is smaller than 15 pixels, as on a display that is not retina.
- Text is a `str`, not a begin and an end pointer: positions in it are byte offsets, and a NUL inside it does not end
  it.
- Only the 16-bit `Wchar` (no `IMGUI_USE_WCHAR32`), and only the stb_truetype loader (no FreeType).
- Obsolete API is not ported: `GetTexDataAsAlpha8`/`RGBA32`, `Build`, `AddCustomRectFontGlyph`, `Font::Scale`,
  `PixelSnapV`, the old `TexID`.
- A font file that cannot be loaded prints a line instead of `IM_ASSERT_USER_ERROR`. No debug log.
- The bit fields of a glyph are plain fields, and the baked fonts are a vector of pointers instead of
  `ImStableVector`.
- `cosf`, `sinf` and `acosf` are `std/math` in `f64`, narrowed; they matched on the tested input only.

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

It drives the fonts with `FontContext` by hand.
The button, the click counter and the slider are written by hand. They are not widgets and go away with the core.
The Metal setup (device, layer, render pass) is in the example, as in the `main.mm` of the original examples.
