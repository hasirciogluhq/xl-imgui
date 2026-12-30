# Notes

## xlang

Seen with compiler v1.0.0-rc.32 and stdlib v2.3.4.

- There is no `union` (E0002).
- A constant struct needs its type: `const X: T = T { ... }`.
- Function pointers compare with `==` and with `nil`, and a zeroed one is `nil`.
- `assert!(cond, "message")`, imported with `from "std" import assert`.
- C interop: `declare fn`, `@library("name")`, `@repr(c)`, `export(c)`, `fn(c)(...)`.
- `std/time` has no monotonic clock; on macOS use `clock_gettime_nsec_np(8)`.
- No SIMD vector types were found in the stdlib.
- `std/collections/sort` has `sortUnstableSlice<T>(slice, cmp)`; `cmp` takes two `*T` and returns `i32`.
- `#if debug` can stand inside a function body.
- `xl test` runs inline tests only of modules reached from `index.xl`; for others use `xl test --test <file>`.
- `std/math` `sqrt` in `f64`, narrowed to `f32`, matched `sqrtf` in the stb_truetype parity test.
- Modules may import each other in a cycle.
- The methods of a class stand in the class; another module cannot add them with `impl`.
- `from` is a reserved word.
- A default parameter value cannot be a negative literal (E0769); use a named constant.
- There is no `\u` escape in strings.
- `&ARR[0]` of a `const` array is a stable address.

## xl-window

- It does not draw. A renderer attaches to the view of `rawWindowHandle()`; see `createSurface` in
  `examples/shapes.xl`.
- **Decided by the owner:** xl-window is only for the window and its events. Use its public API only, never its
  `platform/` modules. Graphics backends call the system API directly; there is no separate Metal or objc package.
- The Objective-C runtime and Metal declarations are in `src/backends/metal/api.xl`. Every prototype of
  `objc_msgSend` needs its own declaration.
- Events still arrive after `exiting` deleted the window; check the pointer before using it.
- `XL_WINDOW_HEADLESS=1` runs without showing a window. It has no Wayland backend.

## Testing

- `test/parity/run.sh` builds the C++ side from `imgui/` with `-ffp-contract=off -DIMGUI_DISABLE_SSE`, writes
  `draw.golden` and compares. CI has no `imgui/` clone and compares with the committed golden file.
- `test/parity/text.xl` and `truetype.xl` read `test/parity/fonts/`, so they run from the root of the project.
- `MTL_DEBUG_LAYER=1` turns the Metal API validation on.
- `test/metal/renderer.xl` draws offscreen and checks pixels; run it after any change of the renderer.
- `examples/shapes.xl --frames N` exits after N frames.

## Source sizes

Dear ImGui is about 52k lines of core plus stb; `imgui_demo.cpp` alone is 11.6k.
