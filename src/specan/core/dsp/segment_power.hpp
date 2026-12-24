#pragma once

#include <complex>
#include <cstddef>
#include <span>
#include <vector>

namespace specan {

enum class Detector {
    average,
    peak,
};

// Reduces the spectra of many segments to one power per bin.
class SegmentPower {
  public:
    SegmentPower(std::size_t bin_count, Detector detector)
        : power_(bin_count), detector_(detector) {}

    void add(std::span<const std::complex<float>> spectrum);
    // Adds what another thread has collected.
    void merge(const SegmentPower& other);
    void reset() noexcept;

    // Has to be multiplied by scale().
    [[nodiscard]] std::span<const float> power() const noexcept {
        return power_;
    }
    [[nodiscard]] float scale() const noexcept;
    [[nodiscard]] std::size_t segments() const noexcept {
        return segments_;
    }

  private:
    std::vector<float> power_;
    Detector detector_;
    std::size_t segments_ = 0;
};

} // namespace specan
