#pragma once

#include <cstdint>

namespace specan {

struct FrequencyRange {
    std::uint64_t start_hz;
    std::uint64_t stop_hz;

    friend bool operator==(const FrequencyRange&, const FrequencyRange&) = default;
};

} // namespace specan
