# specan

What the spectrum analyzers [hackrf-specan](https://github.com/kethan1/hackrf-specan) and [bladeRF-specan](https://github.com/kethan1/bladeRF-specan) have in common.

| Library | |
| --- | --- |
| `specan::core` | Signal processing, spectrum layouts, band plans, spur rejection |
| `specan::display` | Traces, density, waterfall and axes, reduced to pixels |
| `specan::recording` | Recording files and their playback |
| `specan::ui` | The window: plots, panels, recordings |
| `specan::testing` | Signals, spectra and files for tests |

## Writing a program

Add this repository as a submodule and link `specan::ui`:

```cmake
add_subdirectory(extern/specan)
target_link_libraries(my-specan PRIVATE specan::ui)
```

Then implement `specan::ui::Receiver` for your radio and pass it to `specan::ui::run()`. A receiver describes the spectrum with a `SpectrumLayout`, delivers it to a `SpectrumConsumer`, and brings the panels with its controls.

## Packaging

A program that has this repository in `extern/specan` gets packages for Linux, Windows and macOS from this job:

```yaml
jobs:
  build:
    uses: kethan1/specan/.github/workflows/program.yml@main
    with:
      program: hackrf-specan
      radio: hackrf # or bladerf
```

The work is done by scripts that also run without GitHub:

| Script | |
| --- | --- |
| `packaging/dependencies.sh` | Builds the libraries that go into a package |
| `packaging/build.sh` | Builds, tests and packages the project in the current directory |
| `packaging/try-appimage.sh` | Starts an AppImage in several Linux distributions |

## Building

You need CMake 3.21, a C++20 compiler, Qt 6.8 and FFTW 3, and Catch2 for the tests. On Ubuntu 26.04:

```sh
sudo apt install build-essential cmake pkg-config qt6-base-dev qt6-base-private-dev \
    qt6-shadertools-dev libfftw3-dev catch2

cmake -B build
cmake --build build -j"$(nproc)"
ctest --test-dir build
```

`-DSPECAN_BUILD_GUI=OFF` does without Qt. `-DSPECAN_SANITIZE=address,undefined` or `thread` builds with sanitizers.

Run `./format.sh` before you commit.
