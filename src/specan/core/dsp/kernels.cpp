#include "specan/core/dsp/kernels.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>

#if defined(SPECAN_MULTIARCH)
#define SPECAN_KERNEL __attribute__((target_clones("arch=haswell", "default")))
#else
#define SPECAN_KERNEL
#endif

namespace specan::kernels {
namespace {

// Keeps log10 finite for bins that hold no power at all, such as those of a disconnected input.
constexpr float MIN_POWER = 1e-20F;

// Inlined into the kernels below, so that each clone gets its own copy.
#if defined(__GNUC__)
#define SPECAN_INLINE [[gnu::always_inline]] inline
#else
#define SPECAN_INLINE inline
#endif

template <typename T>
SPECAN_INLINE void multiply(const T* in, const float* coefficients, float* result,
                            std::size_t count) {
    for (std::size_t n = 0; n < count; ++n) {
        result[n] = static_cast<float>(in[n]) * coefficients[n];
    }
}

template <typename Sample>
SPECAN_INLINE std::complex<float> mean_of(std::span<const Sample> samples) {
    // Keeps the sums of a chunk within 32 bits.
    constexpr std::size_t CHUNK = std::size_t{1} << 15;

    std::int64_t total_i = 0;
    std::int64_t total_q = 0;
    for (std::size_t start = 0; start < samples.size(); start += CHUNK) {
        const std::size_t stop = std::min(start + CHUNK, samples.size());
        std::int32_t sum_i = 0;
        std::int32_t sum_q = 0;
        for (std::size_t n = start; n < stop; ++n) {
            sum_i += samples[n].i;
            sum_q += samples[n].q;
        }
        total_i += sum_i;
        total_q += sum_q;
    }
    const auto count = static_cast<float>(std::max<std::size_t>(samples.size(), 1));
    return {static_cast<float>(total_i) / count, static_cast<float>(total_q) / count};
}

template <typename T> SPECAN_INLINE int peak_of(const T* in, std::size_t count) {
    T low = 0;
    T high = 0;
    for (std::size_t n = 0; n < count; ++n) {
        low = low < in[n] ? low : in[n];
        high = high > in[n] ? high : in[n];
    }
    return std::max(-static_cast<int>(low), static_cast<int>(high));
}

} // namespace

SPECAN_KERNEL
void apply_window(std::span<const IqSample> samples, std::span<const float> window,
                  std::span<std::complex<float>> out) {
    assert(window.size() == samples.size() * 2 && out.size() == samples.size());
    multiply(reinterpret_cast<const std::int8_t*>(samples.data()), window.data(),
             reinterpret_cast<float*>(out.data()), window.size());
}

SPECAN_KERNEL
void apply_window(std::span<const WideIqSample> samples, std::span<const float> window,
                  std::span<std::complex<float>> out) {
    assert(window.size() == samples.size() * 2 && out.size() == samples.size());
    multiply(reinterpret_cast<const std::int16_t*>(samples.data()), window.data(),
             reinterpret_cast<float*>(out.data()), window.size());
}

SPECAN_KERNEL
std::complex<float> mean(std::span<const IqSample> samples) {
    return mean_of(samples);
}

SPECAN_KERNEL
std::complex<float> mean(std::span<const WideIqSample> samples) {
    return mean_of(samples);
}

SPECAN_KERNEL
void add_power(std::span<const std::complex<float>> spectrum, std::span<float> power) {
    assert(spectrum.size() == power.size());

    const auto* in = reinterpret_cast<const float*>(spectrum.data());
    float* sum = power.data();
    const std::size_t count = power.size();

    for (std::size_t n = 0; n < count; ++n) {
        sum[n] += in[2 * n] * in[2 * n] + in[2 * n + 1] * in[2 * n + 1];
    }
}

SPECAN_KERNEL
void max_power(std::span<const std::complex<float>> spectrum, std::span<float> power) {
    assert(spectrum.size() == power.size());

    const auto* in = reinterpret_cast<const float*>(spectrum.data());
    float* peak = power.data();
    const std::size_t count = power.size();

    for (std::size_t n = 0; n < count; ++n) {
        const float value = in[2 * n] * in[2 * n] + in[2 * n + 1] * in[2 * n + 1];
        peak[n] = peak[n] > value ? peak[n] : value;
    }
}

SPECAN_KERNEL
void add(std::span<const float> in, std::span<float> inout) {
    assert(in.size() == inout.size());

    const float* source = in.data();
    float* sum = inout.data();
    const std::size_t count = in.size();

    for (std::size_t n = 0; n < count; ++n) {
        sum[n] += source[n];
    }
}

SPECAN_KERNEL
void scale(std::span<const float> in, float factor, std::span<float> out) {
    assert(in.size() == out.size());

    const float* source = in.data();
    float* result = out.data();
    const std::size_t count = in.size();

    for (std::size_t n = 0; n < count; ++n) {
        result[n] = source[n] * factor;
    }
}

SPECAN_KERNEL
void raise_to_max(std::span<const float> in, std::span<float> inout) {
    assert(in.size() == inout.size());

    const float* source = in.data();
    float* held = inout.data();
    const std::size_t count = in.size();

    for (std::size_t n = 0; n < count; ++n) {
        held[n] = held[n] > source[n] ? held[n] : source[n];
    }
}

SPECAN_KERNEL
void lower_to_min(std::span<const float> in, std::span<float> inout) {
    assert(in.size() == inout.size());

    const float* source = in.data();
    float* held = inout.data();
    const std::size_t count = in.size();

    for (std::size_t n = 0; n < count; ++n) {
        const bool keep = held[n] < source[n] && held[n] > 0.0F;
        held[n] = keep ? held[n] : source[n];
    }
}

SPECAN_KERNEL
void blend(std::span<const float> in, float weight, std::span<float> inout) {
    assert(in.size() == inout.size());

    const float* source = in.data();
    float* average = inout.data();
    const std::size_t count = in.size();

    for (std::size_t n = 0; n < count; ++n) {
        const float blended = average[n] + weight * (source[n] - average[n]);
        average[n] = average[n] > 0.0F ? blended : source[n];
    }
}

SPECAN_KERNEL
MinMax min_max(std::span<const float> values) {
    float low = std::numeric_limits<float>::max();
    float high = std::numeric_limits<float>::lowest();

    for (const float value : values) {
        low = low < value ? low : value;
        high = high > value ? high : value;
    }
    return {low, high};
}

SPECAN_KERNEL
std::uint8_t max_level(std::span<const std::uint8_t> levels) {
    std::uint8_t high = 0;
    for (const std::uint8_t level : levels) {
        high = high > level ? high : level;
    }
    return high;
}

SPECAN_KERNEL
int peak_magnitude(std::span<const IqSample> samples) {
    return peak_of(reinterpret_cast<const std::int8_t*>(samples.data()), samples.size() * 2);
}

SPECAN_KERNEL
int peak_magnitude(std::span<const WideIqSample> samples) {
    return peak_of(reinterpret_cast<const std::int16_t*>(samples.data()), samples.size() * 2);
}

SPECAN_KERNEL
void to_decibels(std::span<const float> power, std::span<float> decibels) {
    assert(power.size() == decibels.size());

    const float* source = power.data();
    float* result = decibels.data();
    const std::size_t count = power.size();

    for (std::size_t n = 0; n < count; ++n) {
        const float value = source[n] > MIN_POWER ? source[n] : MIN_POWER;
        result[n] = 10.0F * std::log10(value);
    }
}

SPECAN_KERNEL
void to_levels(std::span<const float> power, std::span<std::uint8_t> levels) {
    assert(power.size() == levels.size());

    const float* source = power.data();
    std::uint8_t* result = levels.data();
    const std::size_t count = power.size();

    for (std::size_t n = 0; n < count; ++n) {
        const float value = source[n] > MIN_POWER ? source[n] : MIN_POWER;
        float level = 255.5F + 20.0F * std::log10(value);
        level = level > 0.0F ? level : 0.0F;
        level = level < 255.0F ? level : 255.0F;
        result[n] = static_cast<std::uint8_t>(static_cast<int>(level));
    }
}

SPECAN_KERNEL
void fold_counts(std::span<const float> kept, std::span<const float> gained,
                 std::span<std::uint32_t> counts, std::span<float> shares) {
    assert(kept.size() == counts.size() && gained.size() == counts.size() &&
           shares.size() == counts.size());

    const float* keep = kept.data();
    const float* gain = gained.data();
    std::uint32_t* count = counts.data();
    float* share = shares.data();
    const std::size_t columns = counts.size();

    for (std::size_t n = 0; n < columns; ++n) {
        share[n] = share[n] * keep[n] + static_cast<float>(static_cast<int>(count[n])) * gain[n];
        count[n] = 0;
    }
}

SPECAN_KERNEL
void to_shades(std::span<const float> shares, std::span<std::uint8_t> shades) {
    assert(shares.size() == shades.size());

    constexpr float DECADES = 4.0F;
    const float* source = shares.data();
    std::uint8_t* result = shades.data();
    const std::size_t count = shares.size();

    for (std::size_t n = 0; n < count; ++n) {
        const float value = source[n] > MIN_POWER ? source[n] : MIN_POWER;
        float shade = 255.5F + 255.0F / DECADES * std::log10(value);
        shade = shade > 0.0F ? shade : 0.0F;
        shade = shade < 255.0F ? shade : 255.0F;
        result[n] = static_cast<std::uint8_t>(static_cast<int>(shade));
    }
}

} // namespace specan::kernels
