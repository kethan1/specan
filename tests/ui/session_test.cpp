#include "specan/ui/session.hpp"

#include <QCoreApplication>
#include <catch2/catch_test_macros.hpp>

#include "specan/testing/qt_events.hpp"
#include "specan/testing/temporary_directory.hpp"
#include "ui/scripted_receiver.hpp"

using namespace specan;
using namespace specan::ui;
using test::process_events_until;
using test::ScriptedReceiver;

namespace {

std::unique_ptr<Receiver> make_receiver(SpectrumConsumer& consumer) {
    return std::make_unique<ScriptedReceiver>(consumer);
}

} // namespace

TEST_CASE("frames reach the GUI thread and follow the settings", "[session]") {
    int argc = 0;
    const QCoreApplication app(argc, nullptr);

    Session session(make_receiver);
    const DisplayFrame* frame = nullptr;
    QObject::connect(&session, &Session::frame_arrived,
                     [&frame](const DisplayFrame* arrived) { frame = arrived; });

    session.apply({.viewport = {.columns = 300}});
    session.receiver().set_running(true);
    REQUIRE(process_events_until([&] { return frame != nullptr && !frame->peaks.empty(); }));
    CHECK(frame->layout == session.receiver().layout());
    CHECK(frame->traces[0].size() == 300);

    session.receiver().set_running(false);
    session.apply({.viewport = {.left = 0.4, .right = 0.6, .columns = 500}});
    CHECK(process_events_until([&] { return frame->traces[0].size() == 500; }));
}

TEST_CASE("a recording takes the place of the receiver until it is closed", "[session]") {
    int argc = 0;
    const QCoreApplication app(argc, nullptr);
    const test::TemporaryDirectory directory;
    const auto path = directory / "a.specan";

    // The carrier at 110 MHz is a harmonic of this clock.
    SpectrumLayout recorded = *test::coarse_layout({100});
    recorded.clock_hz = 11e6;

    Session session(make_receiver);
    auto& receiver = dynamic_cast<ScriptedReceiver&>(session.receiver());
    const DisplayFrame* frame = nullptr;
    QObject::connect(&session, &Session::frame_arrived,
                     [&frame](const DisplayFrame* arrived) { frame = arrived; });
    const auto starts_at = [&frame](double hz) {
        return frame != nullptr && frame->layout->bands.front().start_hz == hz;
    };

    receiver.set_layout(std::make_shared<const SpectrumLayout>(recorded));
    receiver.set_running(true);
    session.start_recording(path);
    REQUIRE(process_events_until(
        [&] { return session.recording_status()->length > std::chrono::milliseconds(300); }));
    session.stop_recording();
    CHECK_FALSE(session.recording_status().has_value());

    receiver.set_layout(test::coarse_layout({900}));
    REQUIRE(process_events_until([&] { return starts_at(900e6); }));

    receiver.set_running(false);
    session.open_recording(path);
    CHECK(frame == nullptr);
    REQUIRE(process_events_until([&] { return starts_at(100e6); }));
    REQUIRE(process_events_until([&] { return !session.player()->state().is_playing; }));
    // How many there are depends on how often the system wakes up the threads.
    CHECK(frame->waterfall.row_count > 1);

    const auto carrier = [&frame] { return frame->traces[0][ScriptedReceiver::CARRIER_BIN]; };
    session.apply({.viewport = {.columns = 80}});
    REQUIRE(process_events_until([&] { return frame->traces[0].size() == 80; }));
    const float before = carrier();
    session.apply({.viewport = {.columns = 80}, .reject_spurs = true});
    CHECK(process_events_until([&] { return carrier() < before - 10.0F; }));

    session.close_recording();
    CHECK(session.player() == nullptr);
    CHECK(process_events_until([&] { return starts_at(900e6); }));
}
