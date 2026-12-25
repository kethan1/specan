#pragma once

#include <optional>
#include <string_view>

namespace specan {

// Removes a number from the front of a text, whatever the language of the system.
[[nodiscard]] std::optional<double> take_number(std::string_view& text);

} // namespace specan
