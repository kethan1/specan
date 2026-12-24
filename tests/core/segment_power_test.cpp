#include "specan/core/dsp/segment_power.hpp"

#include <algorithm>
#include <array>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

using namespace specan;

TEST_CASE("merged segments match those of a single thread", "[segments]") {
    constexpr std::array<std::array<std::complex<float>, 3>, 3> SPECTRA{
        {{{{1, 0}, {0, 2}, {0, 0}}}, {{{0, 3}, {0, 0}, {1, 1}}}, {{{2, 0}, {1, 0}, {0, 4}}}}};
    const auto detector = GENERATE(Detector::average, Detector::peak);

    SegmentPower single(3, detector);
    SegmentPower merged(3, detector);
    for (const auto& spectrum : SPECTRA) {
        single.add(spectrum);
        SegmentPower part(3, detector);
        part.add(spectrum);
        merged.merge(part);
    }

    const std::array<float, 3> expected = detector == Detector::average
                                              ? std::array{14.0F, 5.0F, 18.0F}
                                              : std::array{9.0F, 4.0F, 16.0F};
    for (const SegmentPower* power : {&single, &merged}) {
        CHECK(power->segments() == 3);
        CHECK(power->scale() == (detector == Detector::average ? 1.0F / 3.0F : 1.0F));
        CHECK(std::ranges::equal(power->power(), expected));
    }
}
