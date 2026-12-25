#include "specan/core/text/number_text.hpp"

#include <locale>
#include <sstream>
#include <string>

namespace specan {

// std::from_chars would be simpler, but reads only integers on systems before macOS 26.
std::optional<double> take_number(std::string_view& text) {
    std::istringstream stream{std::string(text)};
    stream.imbue(std::locale::classic());
    double value = 0.0;
    if (!(stream >> value)) {
        return std::nullopt;
    }
    text.remove_prefix(stream.eof() ? text.size() : static_cast<std::size_t>(stream.tellg()));
    return value;
}

} // namespace specan
