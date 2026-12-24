#pragma once

#include <complex>
#include <cstddef>
#include <memory>
#include <span>

namespace specan {

enum class FftDirection {
    forward,
    inverse,
};

enum class FftPlanning {
    // Picks an algorithm that is usually good.
    quick,
    // Tries many of them, which can take a second. Pays off for signals that never pause.
    thorough,
};

// An unnormalized complex transform that owns its aligned buffers.
class Fft {
  public:
    explicit Fft(std::size_t size, FftDirection direction = FftDirection::forward,
                 FftPlanning planning = FftPlanning::quick);
    ~Fft();

    Fft(Fft&&) noexcept;
    Fft& operator=(Fft&&) noexcept;

    [[nodiscard]] std::size_t size() const noexcept {
        return size_;
    }
    [[nodiscard]] std::span<std::complex<float>> input() noexcept;
    [[nodiscard]] std::span<std::complex<float>> output() noexcept;

    void execute() noexcept;

  private:
    struct Plan;

    std::size_t size_;
    std::unique_ptr<Plan> plan_;
};

} // namespace specan
