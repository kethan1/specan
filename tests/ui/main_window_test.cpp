#include "specan/ui/main_window.hpp"

#include <QAction>
#include <QApplication>
#include <QFile>
#include <QLabel>
#include <algorithm>
#include <catch2/catch_test_macros.hpp>

#include "specan/testing/qt_events.hpp"
#include "specan/testing/recordings.hpp"
#include "specan/testing/temporary_directory.hpp"
#include "specan/ui/plot/playback_bar.hpp"
#include "ui/scripted_receiver.hpp"

using namespace specan;
using namespace specan::ui;
using test::process_events_until;
using test::ScriptedReceiver;

namespace {

class Fixture {
  public:
    explicit Fixture(const Settings& settings = {})
        : window([this](SpectrumConsumer& consumer) { return make_receiver(consumer); }, settings) {
    }

    [[nodiscard]] QAction& action(const QString& text) const {
        const auto actions = window.findChildren<QAction*>();
        const auto found = std::ranges::find(actions, text, &QAction::text);
        REQUIRE(found != actions.end());
        return **found;
    }
    [[nodiscard]] bool shows(const QString& text) const {
        return std::ranges::any_of(window.findChildren<QLabel*>(), [&](const QLabel* label) {
            return label->text().contains(text);
        });
    }

  private:
    std::unique_ptr<Receiver> make_receiver(SpectrumConsumer& consumer) {
        auto created = std::make_unique<ScriptedReceiver>(consumer);
        receiver = created.get();
        return created;
    }

    int argc_ = 0;
    QApplication app_{argc_, nullptr};

  public:
    ScriptedReceiver* receiver = nullptr;
    MainWindow window;
};

} // namespace

// A linker leaves out the files in a static library unless something refers to them.
TEST_CASE("the shaders come with the library", "[window]") {
    for (const char* name : {"canvas.vert", "spectrum.frag", "waterfall.frag"}) {
        CHECK(QFile::exists(QString(":/shaders/%1.qsb").arg(name)));
    }
}

TEST_CASE("the window shows the panels of the receiver and starts it", "[window]") {
    const Fixture fixture;
    CHECK(fixture.shows("sweep"));
    CHECK(fixture.shows("gain"));
    CHECK(fixture.receiver->is_running());
    CHECK(fixture.shows("Test radio 1"));

    fixture.action("Stop").trigger();
    CHECK_FALSE(fixture.receiver->is_running());
    CHECK(fixture.shows("Stopped"));
    CHECK(fixture.action("Run").toolTip().contains("test radio"));
}

TEST_CASE("what the receiver reports ends up in the status bar", "[window]") {
    const Fixture fixture;
    fixture.receiver->set_statistics(
        {.sweeps = 1000.0, .headroom_db = 12.0, .is_overloaded = false, .loss = "3 samples lost"});
    CHECK(process_events_until([&] { return fixture.shows("3 samples lost   12 dB headroom"); }));
}

TEST_CASE("the receiver pauses while a recording is open", "[window]") {
    const test::TemporaryDirectory directory;
    const auto path = directory / "a.specan";
    test::make_recording(path, 10);

    Fixture fixture;
    fixture.window.open_recording(QString::fromStdString(path.string()));
    CHECK_FALSE(fixture.receiver->is_running());
    CHECK_FALSE(fixture.receiver->is_available());
    CHECK(fixture.shows("a.specan, recorded on"));

    emit fixture.window.findChild<PlaybackBar*>()->close_requested();
    CHECK(fixture.receiver->is_running());
    CHECK(fixture.receiver->is_available());
    CHECK(fixture.shows("Test radio 1"));
}
