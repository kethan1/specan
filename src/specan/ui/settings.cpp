#include "specan/ui/settings.hpp"

#include <QLocale>
#include <array>

#include "specan/ui/settings_store.hpp"

namespace specan::ui {
namespace {

template <std::size_t N> int to_bits(const std::array<bool, N>& flags) {
    int bits = 0;
    for (std::size_t n = 0; n < N; ++n) {
        bits |= flags[n] ? 1 << n : 0;
    }
    return bits;
}

template <std::size_t N>
std::array<bool, N> read_flags(const QSettings& store, const char* key,
                               const std::array<bool, N>& fallback) {
    const int bits = store.value(key, to_bits(fallback)).toInt();
    std::array<bool, N> flags{};
    for (std::size_t n = 0; n < N; ++n) {
        flags[n] = (bits >> n & 1) != 0;
    }
    return flags;
}

// Without a hint, most of the bands that are used in the Americas are those of the United States.
Region local_region() {
    switch (QLocale::system().territory()) {
    case QLocale::AnyTerritory:
    case QLocale::UnitedStates:
    case QLocale::Canada:
    case QLocale::Mexico:
        return Region::united_states;
    default:
        return Region::europe;
    }
}

} // namespace

Settings load_settings(const QSettings& store) {
    Settings settings;
    settings.traces = read_flags(store, "display/traces", settings.traces);
    settings.average_length = static_cast<std::uint32_t>(
        read_number(store, "display/average_length", settings.average_length, 1, 10'000));
    settings.waterfall_rows_per_second = read_number(store, "display/waterfall_rows_per_second",
                                                     settings.waterfall_rows_per_second, 1, 60);
    settings.palette = read_enum(store, "display/palette", settings.palette, PALETTES.back());
    settings.show_peaks = store.value("display/show_peaks", settings.show_peaks).toBool();
    settings.show_density = store.value("display/show_density", settings.show_density).toBool();

    settings.region = read_enum(store, "bands/region", local_region(), Region::europe);
    settings.bands = read_flags(store, "bands/shown", settings.bands);

    const LevelRange levels{
        .bottom_db = read_number(store, "display/bottom_db", settings.levels.bottom_db, -200, 50),
        .top_db = read_number(store, "display/top_db", settings.levels.top_db, -200, 50),
    };
    if (levels.bottom_db < levels.top_db) {
        settings.levels = levels;
    }
    return settings;
}

void save_settings(QSettings& store, const Settings& settings) {
    store.setValue("display/traces", to_bits(settings.traces));
    store.setValue("display/average_length", settings.average_length);
    store.setValue("display/waterfall_rows_per_second", settings.waterfall_rows_per_second);
    store.setValue("display/palette", static_cast<int>(settings.palette));
    store.setValue("display/show_peaks", settings.show_peaks);
    store.setValue("display/show_density", settings.show_density);
    store.setValue("bands/region", static_cast<int>(settings.region));
    store.setValue("bands/shown", to_bits(settings.bands));
    store.setValue("display/bottom_db", settings.levels.bottom_db);
    store.setValue("display/top_db", settings.levels.top_db);
}

} // namespace specan::ui
