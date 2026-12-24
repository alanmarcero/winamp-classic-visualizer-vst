# Winamp Classic Visualizer

Spectrum analyzer and oscilloscope modeled on Winamp's classic 76 x 16 main-window visualizer as a VST3 plugin. Audio passes through untouched while the editor renders classic Winamp spectrum bars and oscilloscope traces.

[Download latest release](https://github.com/alanmarcero/winamp-classic-visualizer-vst-releases/releases/latest) | [Install with OpenVST Manager](https://github.com/alanmarcero/alan-m-OpenVSTManager-releases/releases/latest) | [All plugins](https://alanmarcero.com/plugins)

![Winamp Classic Visualizer spectrum analyzer view](docs/screenshots/preview.png)

## Features

- Passes mono or stereo audio through unmodified with zero added latency.
- Left-click the display to cycle modes (Disabled, Spectrum analyzer, Oscilloscope); right-click or press **Visualizer Options & Themes** to open Winamp's visualizer menu.
- Spectrum analyzer sums L + R into a 512-sample Hann window (256-sample hop), runs a radix-2 FFT, and maps 75 semitone-spaced bands using Winamp's `fpow2` warp and 4-point Hermite interpolation.
- Analyzer options match Winamp's classic preferences: Normal, Fire, or Line coloring, Thick or Thin bands, Show peaks toggle, and 5-step Analyzer falloff and Peaks falloff (Slowest to Fastest).
- Oscilloscope reads the top byte of each 16-bit sample at 75 points across a 576-sample block with Dots, Lines, or Solid trace styles.
- Four refresh rates that draw on every 1st, 2nd, 3rd, or 4th tick of a 70 Hz clock (70, 35, 23.3, and 17.5 fps). The menu keeps Winamp's labels: Full (70 fps), Half (35 fps, default), Quarter (18 fps), and Eighth (9 fps).
- Load any classic Winamp skin's `viscolor.txt` palette or restore default colors, and scale the 76 x 16 pixel buffer by integer zoom from 1x to 10x (default 3x).
- Display mode, coloring, oscilloscope style, band width, peaks, falloff speeds, and refresh rate are host-automatable parameters; custom `viscolor.txt` palettes and zoom scale save with the DAW project.

## Screenshots

Oscilloscope mode (Lines style):

![Winamp Classic Visualizer oscilloscope view](docs/screenshots/oscilloscope.png)

## Formats and platforms

| Platform | CMake target | Prebuilt GitHub release |
| --- | --- | --- |
| Windows x64 | VST3, Standalone | `WinampClassicVisualizer-VST3-Windows.zip` |
| macOS | VST3, Standalone | Build from source |
| Linux | VST3, Standalone | Build from source |

All plugins in this suite are in beta. macOS and Linux release builds are not kept up to date yet, so the Windows x64 build is the current prebuilt download. Features and UI layouts can change between releases.

## Build from source

Requires CMake 3.22 or newer and a C++20 compiler. CMake fetches JUCE 8.0.9 and Catch2 v3.9.1 automatically via `FetchContent`.

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

To build and test only the `classic_vis_core` library without JUCE:

```sh
cmake -B build-core -DCMAKE_BUILD_TYPE=Release -DWCV_BUILD_PLUGIN=OFF
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
```

## Provenance and private use notice

This plugin is ported from the Winamp source release (`Src/Winamp/draw_sa.cpp`, `SA.cpp`, `classic_vis.cpp`, `SABuffer.cpp`, `draw.cpp`, and `config.h`), mirrored at [alexfreud/winamp](https://github.com/alexfreud/winamp). Because the `nsutil` FFT body is not in that source release, `Source/Core/Fft.cpp` provides a radix-2 FFT matching the expected output layout.

The referenced Winamp source code is licensed under the Winamp Collaborative License 1.0, which permits modifications for private use only and prohibits distribution of modified versions. Private use only; do not redistribute modified binaries or source. JUCE and Catch2 remain under their respective licenses.
