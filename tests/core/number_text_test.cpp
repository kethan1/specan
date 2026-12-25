#include "specan/core/text/number_text.hpp"

#include <catch2/catch_test_macros.hpp>

using namespace specan;

TEST_CASE("a number is taken from the front of a text", "[text]") {
    std::string_view text = "2.5e3ms";
    CHECK(take_number(text) == 2500.0);
    CHECK(text == "ms");

    text = "-7";
    CHECK(take_number(text) == -7.0);
    CHECK(text.empty());
}

TEST_CASE("a text without a number is left alone", "[text]") {
    for (const std::string_view original : {"", "ms", ".", "-"}) {
        std::string_view text = original;
        CHECK_FALSE(take_number(text).has_value());
        CHECK(text == original);
    }
}
