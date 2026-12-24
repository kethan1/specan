#include "specan/core/dsp/windowed_fft.hpp"

#include <algorithm>
#include <cassert>

#include "specan/core/dsp/kernels.hpp"

namespace specan {

WindowedFft::WindowedFft(std::size_t size, WindowType window, double full_scale,
                         FftPlanning planning)
    : fft_(size, FftDirection::forward, planning) {
    std::vector<double> coefficients = make_window(window, size);
    const double tone_magnitude = full_scale * coherent_gain(coefficients);
    for (double& coefficient : coefficients) {
        coefficient /= tone_magnitude;
        window_.insert(window_.end(), 2, static_cast<float>(coefficient));
    }

    std::ranges::copy(coefficients, fft_.input().begin());
    fft_.execute();
    for (const std::complex<float> value : fft_.output().first(main_lobe_half_width(window))) {
        window_spectrum_.push_back(value.real());
    }
}

void WindowedFft::load(std::size_t position, std::span<const IqSample> samples) {
    load_samples(position, samples);
}

void WindowedFft::load(std::size_t position, std::span<const WideIqSample> samples) {
    load_samples(position, samples);
}

template <typename Sample>
void WindowedFft::load_samples(std::size_t position, std::span<const Sample> samples) {
    assert(position + samples.size() <= size());
    kernels::apply_window(samples, std::span(window_).subspan(2 * position, 2 * samples.size()),
                          fft_.input().subspan(position, samples.size()));
}

// A constant offset is transformed into the spectrum of the window, which only has a few bins.
std::span<const std::complex<float>> WindowedFft::transform(std::complex<float> dc_offset) {
    fft_.execute();

    const std::span<std::complex<float>> spectrum = fft_.output();
    spectrum[0] -= dc_offset * window_spectrum_[0];
    for (std::size_t bin = 1; bin < window_spectrum_.size(); ++bin) {
        spectrum[bin] -= dc_offset * window_spectrum_[bin];
        spectrum[spectrum.size() - bin] -= dc_offset * window_spectrum_[bin];
    }
    return spectrum;
}

} // namespace specan
