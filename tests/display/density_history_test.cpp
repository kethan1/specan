#include "specan/display/density_history.hpp"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <cmath>

#include "specan/testing/layouts.hpp"

using namespace specan;
using namespace std::chrono_literals;

namespace {

const DensityHistory::Clock::time_point START{1h};

class Fixture {
  public:
    void update(double level_db, std::size_t first_bin = 0, std::size_t count = 80) {
        const auto power = static_cast<float>(std::pow(10.0, level_db / 10.0));
        history.update(first_bin, std::vector<float>(count, power));
    }
    int shade(std::size_t level, std::size_t column) const {
        return image.shades[level * image.columns + column];
    }

    std::shared_ptr<const SpectrumLayout> layout = test::coarse_layout();
    DensityHistory history{layout->bin_count,
                           ColumnReducer(*layout, {.columns = layout->bin_count})};
    DensityImage image;
};

} // namespace

TEST_CASE("a level that never changes is all there is", "[density]") {
    Fixture fixture;
    fixture.update(-42.0);
    fixture.history.draw(START, fixture.image);
    CHECK(fixture.image.columns == 80);
    CHECK(fixture.shade(42, 10) == 255);
    CHECK(std::ranges::count(fixture.image.shades, 0) == 127 * 80);
}

TEST_CASE("signals that take turns are shown by their share", "[density]") {
    Fixture fixture;
    for (int n = 0; n < 1000; ++n) {
        fixture.update(n % 100 == 0 ? -20.0 : -80.0);
    }
    fixture.history.draw(START, fixture.image);
    // A hundredth is halfway down a scale of four decades.
    CHECK(std::abs(fixture.shade(20, 5) - 128) <= 1);
    CHECK(fixture.shade(80, 5) >= 254);
}

TEST_CASE("only what is measured again fades", "[density]") {
    Fixture fixture;
    fixture.update(-20.0);
    fixture.history.draw(START, fixture.image);

    fixture.update(-60.0, 0, 40);
    fixture.history.draw(START + 500ms, fixture.image);
    CHECK(fixture.shade(20, 10) < 255);
    CHECK(fixture.shade(20, 10) > 200);
    CHECK(fixture.shade(60, 10) > 200);
    CHECK(fixture.shade(20, 60) == 255);

    fixture.update(-60.0, 0, 40);
    fixture.history.draw(START + 30s, fixture.image);
    CHECK(fixture.shade(20, 10) == 0);
    CHECK(fixture.shade(60, 10) == 255);
}

TEST_CASE("levels beyond the scale end up at its ends", "[density]") {
    Fixture fixture;
    fixture.update(10.0, 0, 40);
    fixture.update(-300.0, 40, 40);
    fixture.history.draw(START, fixture.image);
    CHECK(fixture.shade(0, 10) == 255);
    CHECK(fixture.shade(DensityImage::LEVELS - 1, 60) == 255);
}
