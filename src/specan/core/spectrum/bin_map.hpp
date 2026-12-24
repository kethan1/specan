#pragma once

#include <cstdint>
#include <vector>

#include "specan/core/spectrum/spectrum_layout.hpp"

namespace specan {

// Where a run of FFT bins belongs in a spectrum.
struct BinSlice {
    std::uint32_t fft_bin = 0;
    std::uint32_t first_bin = 0;
    std::uint32_t count = 0;

    friend bool operator==(const BinSlice&, const BinSlice&) = default;
};

// Fills a layout with bands and finds out which FFT bins belong to them. Bands and tunings have to
// share a grid of bins, on which their positions are given.
class BinMap {
  public:
    explicit BinMap(SpectrumLayout& layout) : layout_(layout) {}

    // Bands have to be added in order of frequency.
    void add_band(double start_hz, std::uint32_t position, std::uint32_t bin_count);

    // The parts of `count` bins from a position on that belong to a band.
    [[nodiscard]] std::vector<BinSlice> slices(std::uint32_t fft_bin, std::uint32_t position,
                                               std::uint32_t count) const;

  private:
    SpectrumLayout& layout_;
    std::vector<std::uint32_t> positions_;
};

} // namespace specan
