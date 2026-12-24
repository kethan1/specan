#include "specan/core/dsp/windowed_fft.hpp"

#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cmath>

#include "specan/core/dsp/kernels.hpp"
#include "specan/testing/signals.hpp"

using namespace specan;
using Catch::Matchers::WithinAbs;

TEST_CASE("a full-scale tone has a magnitude of one at any resolution", "[fft]") {
    const auto window = GENERATE(WindowType::rectangular, WindowType::hann,
                                 WindowType::blackman_harris, WindowType::flat_top);
    const auto planning = GENERATE(FftPlanning::quick, FftPlanning::thorough);

    WindowedFft wide(1024, window, 2048.0, planning);
    wide.load(0, test::wide_tone(1024, 100.0 / 1024.0, 2048.0));
    CHECK_THAT(std::abs(wide.transform({})[100]), WithinAbs(1.0, 1e-3));

    WindowedFft narrow(1024, window, 127.0, planning);
    narrow.load(0, test::tone(1024, 100.0 / 1024.0, 127.0));
    CHECK_THAT(std::abs(narrow.transform({})[100]), WithinAbs(1.0, 1e-2));
}

TEST_CASE("a segment can be loaded in pieces", "[fft]") {
    const auto samples = test::wide_tone(1024, 33.3 / 1024.0, 1000.0);
    const std::span<const WideIqSample> all(samples);
    WindowedFft fft(1024, WindowType::hann, 2048.0);

    fft.load(0, all);
    const auto whole = fft.transform({});
    const std::vector<std::complex<float>> expected(whole.begin(), whole.end());

    fft.load(508, all.subspan(508));
    fft.load(0, all.first(7));
    fft.load(7, all.subspan(7, 501));
    CHECK(std::ranges::equal(fft.transform({}), expected));
}

TEST_CASE("the mean of many wide samples does not overflow", "[fft]") {
    const std::vector<WideIqSample> samples(200'000, {.i = 32'767, .q = -32'768});
    const std::complex<float> mean = kernels::mean(std::span(samples));
    CHECK_THAT(mean.real(), WithinAbs(32'767.0, 0.01));
    CHECK_THAT(mean.imag(), WithinAbs(-32'768.0, 0.01));
    CHECK(kernels::peak_magnitude(std::span(samples)) == 32'768);
}
