#pragma once

#include <QSettings>

#include "specan/core/bandplan/band_plan.hpp"
#include "specan/display/display_pipeline.hpp"
#include "specan/ui/canvas/level_range.hpp"
#include "specan/ui/canvas/palette.hpp"

namespace specan::ui {

// What the window remembers. The receiver looks after its own settings.
struct Settings {
    TraceSelection traces{true};
    std::uint32_t average_length = 16;
    double waterfall_rows_per_second = 30.0;
    LevelRange levels;
    Palette palette = Palette::thermal;
    bool show_peaks = true;
    bool show_density = false;
    Region region = Region::united_states;
    BandSelection bands{};

    friend bool operator==(const Settings&, const Settings&) = default;
};

[[nodiscard]] Settings load_settings(const QSettings& store);
void save_settings(QSettings& store, const Settings& settings);

} // namespace specan::ui
