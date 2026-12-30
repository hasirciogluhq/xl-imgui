# xl-imgui

A port of Dear ImGui, the immediate-mode graphical user interface library, for [xlang](https://github.com/hasirciogluhq/xlang).

[![release](https://github.com/hasirciogluhq/xl-imgui/actions/workflows/release.yml/badge.svg)](https://github.com/hasirciogluhq/xl-imgui/actions/workflows/release.yml)

## Status

The port has just started and has no release yet. It has a part of `ImDrawList` (filled rectangles, triangles, convex
polygons, clip rectangles), the mouse events of `ImGuiIO`, a platform backend on
[xl-window](https://github.com/hasirciogluhq/xl-window) and a Metal renderer. There are no widgets and no text yet.

On a Mac:

```sh
xl pkg install
xl run examples/shapes.xl
```

`test/parity/run.sh` compares the draw list with the one of Dear ImGui in `imgui/`, bit by bit.

## Install

After the first release:

```sh
xl pkg install github.com/hasirciogluhq/xl-imgui
```

## Contributing

Contributions are welcome, see [CONTRIBUTING.md](CONTRIBUTING.md). Report security problems [privately](SECURITY.md).

## License

[Apache License 2.0](LICENSE)
