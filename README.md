# specan

What the spectrum analyzers [hackrf-specan](https://github.com/kethan1/hackrf-specan) and [bladeRF-specan](https://github.com/kethan1/bladeRF-specan) have in common.

| Library | |
| --- | --- |
| `specan::core` | Signal processing, spectrum layouts, band plans, spur rejection |
| `specan::display` | Traces, waterfall and axes, reduced to pixels |
| `specan::recording` | Recording files and their playback |
| `specan::testing` | Signals, spectra and files for tests |

## Building

You need CMake 3.21, a C++20 compiler and FFTW 3, and Catch2 for the tests. On Ubuntu 26.04:

```sh
sudo apt install build-essential cmake pkg-config libfftw3-dev catch2

cmake -B build
cmake --build build -j"$(nproc)"
ctest --test-dir build
```

`-DSPECAN_SANITIZE=address,undefined` or `thread` builds with sanitizers.

Run `./format.sh` before you commit.
