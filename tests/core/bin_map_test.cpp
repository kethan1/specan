#include "specan/core/spectrum/bin_map.hpp"

#include <catch2/catch_test_macros.hpp>

using namespace specan;

TEST_CASE("a tuning is cut at the edges of the bands it covers", "[bins]") {
    SpectrumLayout layout;
    BinMap map(layout);
    map.add_band(100e6, 1000, 50);
    map.add_band(200e6, 2000, 80);
    CHECK(layout.bin_count == 130);
    CHECK(layout.bands[1].first_bin == 50);

    CHECK(map.slices(0, 900, 100).empty());
    CHECK(map.slices(0, 990, 100) == std::vector<BinSlice>{{10, 0, 50}});
    CHECK(map.slices(7, 1020, 10) == std::vector<BinSlice>{{7, 20, 10}});
    CHECK(map.slices(0, 1040, 1000) == std::vector<BinSlice>{{0, 40, 10}, {960, 50, 40}});
}
