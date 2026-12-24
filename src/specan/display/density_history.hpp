#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "specan/display/column_reducer.hpp"

namespace specan {

struct DensityImage {
    // From full scale downwards, 1 dB each.
    static constexpr std::size_t LEVELS = 128;

    std::size_t columns = 0;
    // One row per level. 255 is a level that is always there, and zero one that is seen less than
    // once in 10,000 times.
    std::vector<std::uint8_t> shades;
};

// How often each level occurred lately in each pixel column. It shows what a trace cannot, such as
// signals that take turns on a frequency.
class DensityHistory {
  public:
    using Clock = std::chrono::steady_clock;

    DensityHistory(std::size_t bin_count, const ColumnReducer& view);

    void update(std::size_t first_bin, std::span<const float> power);
    // Columns only fade if they were updated since the last call.
    void draw(Clock::time_point now, DensityImage& image);

  private:
    ColumnReducer view_;
    std::vector<float> power_;
    // The levels of an update.
    std::vector<float> columns_;
    std::vector<std::uint8_t> levels_;

    // Rows of columns. Counts are those since the last image.
    std::vector<std::uint32_t> counts_;
    std::vector<float> shares_;
    std::vector<std::uint32_t> visits_;
    std::vector<Clock::time_point> last_visits_;
    std::vector<float> kept_;
    std::vector<float> gained_;
};

} // namespace specan
