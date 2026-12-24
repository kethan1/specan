#include "specan/core/spectrum/spectrum_layout.hpp"

#include <catch2/catch_test_macros.hpp>

#include "specan/testing/layouts.hpp"

using namespace specan;

TEST_CASE("frequencies map back to their bins", "[layout]") {
    const auto layout = test::coarse_layout({100, 900});
    const std::uint32_t second_band = layout->bands[1].first_bin;

    for (const std::uint32_t bin : {0U, 17U, second_band, layout->bin_count - 1}) {
        CHECK(layout->bin_at(layout->frequency_at(bin)) == bin);
    }
    CHECK(layout->bin_at(0) == 0);
    CHECK(layout->bin_at(1e12) == layout->bin_count - 1);
    CHECK(layout->bin_at(130e6) == second_band - 1);
}

TEST_CASE("layouts know whether they cover the same spectrum", "[layout]") {
    const auto layout = test::coarse_layout({100, 900});

    SpectrumLayout finer = *layout;
    finer.bin_width_hz /= 100;
    finer.bin_count *= 100;
    for (Band& band : finer.bands) {
        band.first_bin *= 100;
        band.bin_count *= 100;
    }
    CHECK(layout->covers_same_bands(finer));
    CHECK_FALSE(layout->covers_same_bands(*test::coarse_layout({100, 940})));
    CHECK_FALSE(layout->covers_same_bands(*test::coarse_layout({100})));
}
