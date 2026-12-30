# Plan

## Goal

A from-scratch port of Dear ImGui to xlang, released as a package: the same behavior, and faster where that does not
change the output. It is a port, not a new GUI design.

The reference is `imgui/`, a plain nested clone (not a submodule) of the `master` branch at `34e18a4` (1.93.2 WIP).

## How to port

- Translate by hand, keeping the structure and the order of the original.
- A stage is done when its output matches the C++ output (`test/parity/`).
- **Decided by the owner:** at every milestone, when a piece of work is finished and verified, commit it and push it to
  `main` (no branch or pull request).
- No optimization may change the output. Being faster than C++ is a goal, not a guarantee.

## Stages

| Stage | Content |
| --- | --- |
| 0 | Parity harness: the C++ and the xlang side dump vertices, indices and commands and are compared. |
| 1 | Math, vectors, hash, storage. |
| 2 | stb (truetype, rectpack, textedit), font atlas, draw list. |
| 3 | Context, input, ID, window, layout. |
| 4 | First vertical slice: button, text, software renderer, xl-window, Metal. A clickable window on Mac, release v1.0.0-rc.1. |
| 5 | The remaining widgets. |
| 6 | Tables, navigation, ini. |
| 7 | The full demo. |
| 8 | OpenGL3, D3D11, benchmarks and optimization. |

## Releases

**Decided by the owner:** the first releases are v1 release candidates, at the fitting moment. The first one is
`v1.0.0-rc.1` (the xlang repositories start at `rc.1`), at the end of stage 4: merge the pull request of
release-please then. `xl` never picks an rc by itself, so a user has to name the version.

## Backends

For now there is one platform backend, on xl-window (`src/backends/xlwindow`), and what draws on it. The first
renderer is Metal, because xl-window does not draw and the work is tested on a Mac. Other backends come later.
