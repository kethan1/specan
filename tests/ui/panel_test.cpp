#include <QApplication>
#include <QCheckBox>
#include <QElapsedTimer>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <algorithm>
#include <catch2/catch_test_macros.hpp>
#include <memory>

#include "specan/ui/panels/band_panel.hpp"
#include "specan/ui/panels/frequency_edit.hpp"
#include "specan/ui/panels/gain_slider.hpp"
#include "specan/ui/panels/range_panel.hpp"

using namespace specan;
using namespace specan::ui;

namespace {

constexpr FrequencyRange FULL_RANGE{1'000'000, 6'000'000'000};

std::ptrdiff_t visible_fields(const QWidget& panel) {
    return std::ranges::count_if(panel.findChildren<FrequencyEdit*>(), [](const QWidget* field) {
        return field->visibleRegion().boundingRect().height() == field->height();
    });
}

// New rows are laid out while events are processed.
bool shows_fields(const QWidget& panel, std::ptrdiff_t count) {
    QElapsedTimer timer;
    timer.start();
    while (visible_fields(panel) != count && timer.elapsed() < 2000) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    }
    return visible_fields(panel) == count;
}

} // namespace

TEST_CASE("the ranges of a sweep can be seen, however many there are", "[panels]") {
    int argc = 0;
    const QApplication app(argc, nullptr);

    RangePanel panel({{100'000'000, 120'000'000}}, FULL_RANGE);
    panel.show();
    CHECK(shows_fields(panel, 2));

    std::vector<FrequencyRange> ranges;
    for (std::uint64_t n = 1; n <= 3; ++n) {
        ranges.push_back({n * 100'000'000, n * 100'000'000 + 20'000'000});
    }
    panel.set_ranges(ranges);
    CHECK(shows_fields(panel, 6));

    for (std::uint64_t n = 4; n <= 13; ++n) {
        ranges.push_back({n * 100'000'000, n * 100'000'000 + 20'000'000});
    }
    panel.set_ranges(ranges);
    CHECK(shows_fields(panel, 10));
}

TEST_CASE("a range can be added next to the others", "[panels]") {
    int argc = 0;
    const QApplication app(argc, nullptr);

    RangePanel panel({{100'000'000, 120'000'000}}, FULL_RANGE);
    int changes = 0;
    QObject::connect(&panel, &RangePanel::ranges_changed, [&changes] { ++changes; });
    const auto buttons = panel.findChildren<QPushButton*>();
    const auto button = [&buttons](const QString& text) {
        return *std::ranges::find(buttons, text, &QPushButton::text);
    };

    button("Add range")->click();
    CHECK(panel.ranges() ==
          std::vector<FrequencyRange>{{100'000'000, 120'000'000}, {200'000'000, 220'000'000}});
    button("Full range")->click();
    CHECK(panel.ranges() == std::vector{FULL_RANGE});
    CHECK(changes == 2);

    panel.set_radio_available(false);
    CHECK_FALSE(button("Add range")->isEnabled());
}

TEST_CASE("a slider writes its value in the steps of the radio", "[panels]") {
    int argc = 0;
    const QApplication app(argc, nullptr);

    int gain_db = 16;
    int changes = 0;
    const std::unique_ptr<QWidget> widget(make_gain_slider(
        {.lowest_db = -8, .highest_db = 40, .step_db = 8}, gain_db, [&changes] { ++changes; }));
    auto* slider = widget->findChild<QSlider*>();
    CHECK(slider->value() == 3);

    slider->setValue(slider->maximum());
    CHECK(gain_db == 40);
    slider->setValue(slider->minimum());
    CHECK(gain_db == -8);
    CHECK(changes == 2);
    CHECK(widget->findChild<QLabel*>()->text() == gain_text(-8));
}

TEST_CASE("only the checked bands are scanned", "[panels]") {
    int argc = 0;
    const QApplication app(argc, nullptr);

    BandPanel panel(Region::united_states, {});
    std::vector<FrequencyRange> scanned;
    QObject::connect(&panel, &BandPanel::scan_requested,
                     [&scanned](const std::vector<FrequencyRange>& ranges) { scanned = ranges; });

    auto* scan = panel.findChild<QPushButton*>();
    CHECK_FALSE(scan->isEnabled());
    panel.findChildren<QCheckBox*>().front()->click();
    REQUIRE(scan->isEnabled());
    scan->click();

    BandSelection cellular{};
    cellular[static_cast<std::size_t>(BandCategory::cellular_downlink)] = true;
    CHECK(panel.selection() == cellular);
    CHECK(scanned == to_ranges(find_bands(Region::united_states, cellular)));

    panel.set_radio_available(false);
    CHECK_FALSE(scan->isEnabled());
}
