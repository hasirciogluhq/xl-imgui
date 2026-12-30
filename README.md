# xl-imgui

A port of Dear ImGui, the immediate-mode graphical user interface library, for [xlang](https://github.com/hasirciogluhq/xlang).

[![release](https://github.com/hasirciogluhq/xl-imgui/actions/workflows/release.yml/badge.svg)](https://github.com/hasirciogluhq/xl-imgui/actions/workflows/release.yml)

## Status

The port has just started and has no release yet. It has `ImDrawList` (lines and polylines, rectangles with rounding,
circles, ellipses, Bezier curves, concave polygons, images, text, clip rectangles, channels, callbacks), the font atlas
with the default fonts, the mouse events of `ImGuiIO`, a platform backend on
[xl-window](https://github.com/hasirciogluhq/xl-window) and a Metal renderer with textures. There are no widgets
yet.

On a Mac:

```sh
xl pkg install
xl run examples/shapes.xl
```

`test/parity/run.sh` compares the output with that of Dear ImGui in `imgui/`, bit by bit, and on a Mac `xl run test/metal/renderer.xl`
checks the pixels of the Metal renderer.

## Install

After the first release:

```sh
xl pkg install github.com/hasirciogluhq/xl-imgui
```

## Contributing

Contributions are welcome, see [CONTRIBUTING.md](CONTRIBUTING.md). Report security problems [privately](SECURITY.md).

## License

[Apache License 2.0](LICENSE)
