#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "specan/core/spectrum/spectrum_layout.hpp"

namespace specan::test {

// Bands of 20 MHz, each with 80 bins of 250 kHz.
inline std::shared_ptr<const SpectrumLayout>
coarse_layout(const std::vector<double>& band_starts_mhz = {100}) {
    SpectrumLayout layout{.bin_width_hz = 250e3, .carrier_half_width = 2, .bands = {}};
    for (const double start_mhz : band_starts_mhz) {
        layout.bands.push_back(
            {.start_hz = start_mhz * 1e6, .first_bin = layout.bin_count, .bin_count = 80});
        layout.bin_count += 80;
    }
    return std::make_shared<const SpectrumLayout>(layout);
}

} // namespace specan::test
