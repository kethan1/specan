#include "specan/ui/settings.hpp"

#include <QTemporaryDir>
#include <catch2/catch_test_macros.hpp>

#include "specan/ui/settings_store.hpp"

using namespace specan;
using namespace specan::ui;

namespace {

class SettingsFile {
  public:
    SettingsFile() : store(directory_.filePath("settings.ini"), QSettings::IniFormat) {}

  private:
    QTemporaryDir directory_;

  public:
    QSettings store;
};

} // namespace

TEST_CASE("settings survive being saved", "[settings]") {
    Settings settings;
    settings.traces = {false, true, true, false};
    settings.levels = {.bottom_db = -95, .top_db = -20};
    settings.palette = Palette::viridis;
    settings.show_peaks = false;
    settings.show_density = true;
    settings.region = Region::europe;
    settings.bands = {true, false, true};

    SettingsFile file;
    save_settings(file.store, settings);
    CHECK(load_settings(file.store) == settings);
}

TEST_CASE("missing and broken settings fall back to defaults", "[settings]") {
    SettingsFile file;
    CHECK(load_settings(file.store) == Settings{});

    file.store.setValue("display/palette", 99);
    file.store.setValue("display/top_db", "loud");
    file.store.setValue("display/bottom_db", 40);

    const Settings settings = load_settings(file.store);
    CHECK(settings.palette == Settings{}.palette);
    CHECK(settings.levels == LevelRange{});
}

TEST_CASE("ranges survive being saved", "[settings]") {
    const std::vector<FrequencyRange> ranges{{88'000'000, 108'000'000},
                                             {2'400'000'000, 2'500'000'000}};
    SettingsFile file;
    save_ranges(file.store, "sweep/ranges", ranges);
    CHECK(read_ranges(file.store, "sweep/ranges") == ranges);
    CHECK(read_ranges(file.store, "sweep/none").empty());
}
