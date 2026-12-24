#pragma once

#include <cstddef>
#include <span>

#include "specan/core/dsp/iq_sample.hpp"
#include "specan/core/dsp/segment_power.hpp"
#include "specan/core/dsp/window.hpp"
#include "specan/core/dsp/windowed_fft.hpp"

namespace specan {

// Estimates a power spectrum from half-overlapped FFT segments (Welch's method).
class WelchEstimator {
  public:
    WelchEstimator(std::size_t fft_size, WindowType window, Detector detector);

    // Adds every whole segment in `samples`, without their DC offset. Returns where the next
    // segment starts.
    std::size_t accumulate(std::span<const IqSample> samples);

    // The raw estimate, in FFT order. Multiplied by scale(), a full-scale tone has power 1.
    [[nodiscard]] std::span<const float> power() const noexcept {
        return power_.power();
    }
    [[nodiscard]] float scale() const noexcept {
        return power_.scale();
    }

    [[nodiscard]] std::size_t segments() const noexcept {
        return power_.segments();
    }
    [[nodiscard]] std::size_t hop() const noexcept {
        return fft_.size() / 2;
    }

    void reset() noexcept {
        power_.reset();
    }

  private:
    WindowedFft fft_;
    SegmentPower power_;
};

} // namespace specan
