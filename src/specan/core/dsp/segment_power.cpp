#include "specan/core/dsp/segment_power.hpp"

#include <algorithm>

#include "specan/core/dsp/kernels.hpp"

namespace specan {

void SegmentPower::add(std::span<const std::complex<float>> spectrum) {
    if (detector_ == Detector::average) {
        kernels::add_power(spectrum, power_);
    } else {
        kernels::max_power(spectrum, power_);
    }
    ++segments_;
}

void SegmentPower::merge(const SegmentPower& other) {
    if (detector_ == Detector::average) {
        kernels::add(other.power_, power_);
    } else {
        kernels::raise_to_max(other.power_, power_);
    }
    segments_ += other.segments_;
}

void SegmentPower::reset() noexcept {
    std::ranges::fill(power_, 0.0F);
    segments_ = 0;
}

float SegmentPower::scale() const noexcept {
    if (detector_ == Detector::peak || segments_ == 0) {
        return 1.0F;
    }
    return 1.0F / static_cast<float>(segments_);
}

} // namespace specan
