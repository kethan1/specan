#pragma once

#include <cmath>
#include <cstddef>
#include <numbers>
#include <random>
#include <vector>

#include "specan/core/dsp/iq_sample.hpp"

namespace specan::test {

template <typename Sample>
std::vector<Sample> make_tone(std::size_t count, double cycles_per_sample, double amplitude) {
    using Component = decltype(Sample::i);
    std::vector<Sample> samples(count);
    for (std::size_t n = 0; n < count; ++n) {
        const double phase = 2.0 * std::numbers::pi * cycles_per_sample * static_cast<double>(n);
        samples[n] = {static_cast<Component>(std::lround(amplitude * std::cos(phase))),
                      static_cast<Component>(std::lround(amplitude * std::sin(phase)))};
    }
    return samples;
}

// `cycles_per_sample` is the frequency as a fraction of the sample rate.
inline std::vector<IqSample> tone(std::size_t count, double cycles_per_sample, double amplitude) {
    return make_tone<IqSample>(count, cycles_per_sample, amplitude);
}
inline std::vector<WideIqSample> wide_tone(std::size_t count, double cycles_per_sample,
                                           double amplitude) {
    return make_tone<WideIqSample>(count, cycles_per_sample, amplitude);
}

inline std::vector<IqSample> noise(std::size_t count, double deviation, unsigned seed = 1) {
    std::mt19937 engine(seed);
    std::normal_distribution<double> distribution(0.0, deviation);

    std::vector<IqSample> samples(count);
    for (IqSample& sample : samples) {
        sample = {static_cast<std::int8_t>(std::lround(distribution(engine))),
                  static_cast<std::int8_t>(std::lround(distribution(engine)))};
    }
    return samples;
}

inline double decibels(double power) {
    return 10.0 * std::log10(power);
}

} // namespace specan::test
