#include "specan/core/spectrum/bin_map.hpp"

#include <algorithm>
#include <cstddef>

namespace specan {

void BinMap::add_band(double start_hz, std::uint32_t position, std::uint32_t bin_count) {
    layout_.bands.push_back(
        {.start_hz = start_hz, .first_bin = layout_.bin_count, .bin_count = bin_count});
    layout_.bin_count += bin_count;
    positions_.push_back(position);
}

std::vector<BinSlice> BinMap::slices(std::uint32_t fft_bin, std::uint32_t position,
                                     std::uint32_t count) const {
    std::vector<BinSlice> slices;
    for (std::size_t n = 0; n < positions_.size(); ++n) {
        const Band& band = layout_.bands[n];
        const std::uint32_t first = std::max(position, positions_[n]);
        const std::uint32_t last = std::min(position + count, positions_[n] + band.bin_count);
        if (first < last) {
            slices.push_back({.fft_bin = fft_bin + first - position,
                              .first_bin = band.first_bin + first - positions_[n],
                              .count = last - first});
        }
    }
    return slices;
}

} // namespace specan
