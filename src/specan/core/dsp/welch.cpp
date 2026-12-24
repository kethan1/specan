#include "specan/core/dsp/welch.hpp"

#include <complex>

#include "specan/core/dsp/kernels.hpp"

namespace specan {
namespace {

constexpr double FULL_SCALE = 128.0;

} // namespace

WelchEstimator::WelchEstimator(std::size_t fft_size, WindowType window, Detector detector)
    : fft_(fft_size, window, FULL_SCALE), power_(fft_size, detector) {}

std::size_t WelchEstimator::accumulate(std::span<const IqSample> samples) {
    const std::complex<float> dc_offset = kernels::mean(samples);

    std::size_t offset = 0;
    for (; offset + fft_.size() <= samples.size(); offset += hop()) {
        fft_.load(0, samples.subspan(offset, fft_.size()));
        power_.add(fft_.transform(dc_offset));
    }
    return offset;
}

} // namespace specan
