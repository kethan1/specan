#include "specan/display/density_history.hpp"

#include <algorithm>
#include <cmath>

#include "specan/core/dsp/kernels.hpp"

namespace specan {
namespace {

constexpr double FADING_SECONDS = 0.5;

// to_levels() has twice the resolution.
constexpr std::size_t row_of(std::uint8_t level) {
    return static_cast<std::size_t>(255 - level) / 2;
}

} // namespace

DensityHistory::DensityHistory(std::size_t bin_count, const ColumnReducer& view)
    : view_(view), power_(bin_count), columns_(view.columns()), levels_(view.columns()),
      counts_(view.columns() * DensityImage::LEVELS),
      shares_(view.columns() * DensityImage::LEVELS), visits_(view.columns()),
      last_visits_(view.columns()), kept_(view.columns()), gained_(view.columns()) {}

void DensityHistory::update(std::size_t first_bin, std::span<const float> power) {
    std::ranges::copy(power, power_.begin() + static_cast<std::ptrdiff_t>(first_bin));

    const BinRange range = view_.columns_showing({first_bin, first_bin + power.size()});
    if (range.first >= range.last) {
        return;
    }
    view_.reduce(power_, Extreme::maximum, range, columns_);
    kernels::to_levels(std::span(columns_).subspan(range.first, range.size()),
                       std::span(levels_).subspan(range.first, range.size()));
    for (std::size_t column = range.first; column < range.last; ++column) {
        ++counts_[row_of(levels_[column]) * view_.columns() + column];
        ++visits_[column];
    }
}

void DensityHistory::draw(Clock::time_point now, DensityImage& image) {
    const std::size_t columns = view_.columns();
    for (std::size_t column = 0; column < columns; ++column) {
        if (visits_[column] == 0) {
            kept_[column] = 1.0F;
            gained_[column] = 0.0F;
            continue;
        }
        const std::chrono::duration<double> age = now - last_visits_[column];
        kept_[column] = static_cast<float>(std::exp(-age.count() / FADING_SECONDS));
        gained_[column] = (1.0F - kept_[column]) / static_cast<float>(visits_[column]);
        last_visits_[column] = now;
    }
    std::ranges::fill(visits_, 0U);

    image.columns = columns;
    image.shades.resize(shares_.size());
    for (std::size_t row = 0; row < DensityImage::LEVELS; ++row) {
        const auto shares = std::span(shares_).subspan(row * columns, columns);
        kernels::fold_counts(kept_, gained_, std::span(counts_).subspan(row * columns, columns),
                             shares);
        kernels::to_shades(shares, std::span(image.shades).subspan(row * columns, columns));
    }
}

} // namespace specan
