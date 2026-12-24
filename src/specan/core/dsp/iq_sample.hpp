#pragma once

#include <cstdint>

namespace specan {

struct IqSample {
    std::int8_t i;
    std::int8_t q;
};

// For converters with more than 8 bits.
struct WideIqSample {
    std::int16_t i;
    std::int16_t q;
};

} // namespace specan
