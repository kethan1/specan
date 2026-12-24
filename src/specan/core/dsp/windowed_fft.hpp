#pragma once

#include <complex>
#include <cstddef>
#include <span>
#include <vector>

#include "specan/core/dsp/fft.hpp"
#include "specan/core/dsp/iq_sample.hpp"
#include "specan/core/dsp/window.hpp"

namespace specan {

// Transforms segments of a signal so that a full-scale tone has a magnitude of 1 in its bin.
class WindowedFft {
  public:
    // `full_scale` is the largest value a sample can have.
    WindowedFft(std::size_t size, WindowType window, double full_scale,
                FftPlanning planning = FftPlanning::quick);

    [[nodiscard]] std::size_t size() const noexcept {
        return fft_.size();
    }

    // Provides the samples from `position` on. A segment may be loaded in several pieces.
    void load(std::size_t position, std::span<const IqSample> samples);
    void load(std::size_t position, std::span<const WideIqSample> samples);

    // Transforms the segment without its DC offset, which would look like a carrier at the center
    // frequency. The spectrum is in FFT order and valid until the next segment is loaded.
    [[nodiscard]] std::span<const std::complex<float>> transform(std::complex<float> dc_offset);

  private:
    template <typename Sample>
    void load_samples(std::size_t position, std::span<const Sample> samples);

    Fft fft_;
    // Each coefficient twice, once per component.
    std::vector<float> window_;
    // The transform of the window, from DC to the last bin that is not zero.
    std::vector<float> window_spectrum_;
};

} // namespace specan
