#include "specan/display/display_pipeline.hpp"

#include <algorithm>
#include <atomic>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <thread>

#include "specan/testing/layouts.hpp"

using namespace specan;
using Catch::Matchers::WithinAbs;

namespace {

void sweep(DisplayPipeline& pipeline, const std::vector<float>& power) {
    pipeline.update(0, power);
    pipeline.end_sweep(std::chrono::steady_clock::now());
    pipeline.flush({});
}

const DisplayFrame::Trace& trace(const DisplayFrame& frame, TraceKind kind) {
    return frame.traces[static_cast<std::size_t>(kind)];
}

} // namespace

TEST_CASE("a frame shows the sweep at the size of the viewport", "[pipeline]") {
    const auto layout = test::coarse_layout();
    int frames = 0;
    DisplayPipeline pipeline([&frames] { ++frames; });
    pipeline.apply({.viewport = {.columns = 40}});
    pipeline.begin(layout);

    std::vector<float> power(layout->bin_count, 1e-9F);
    power[30] = 0.01F;
    sweep(pipeline, power);

    CHECK(frames == 1);
    const DisplayFrame* frame = pipeline.take_frame();
    REQUIRE(frame != nullptr);
    CHECK(frame->layout == layout);
    REQUIRE(trace(*frame, TraceKind::live).size() == 40);
    CHECK_THAT(trace(*frame, TraceKind::live)[15], WithinAbs(-20.0, 0.01));
    CHECK_THAT(trace(*frame, TraceKind::live)[30], WithinAbs(-90.0, 0.01));
    CHECK(trace(*frame, TraceKind::max_hold).empty());
    REQUIRE(frame->peaks.size() == 1);
    CHECK(frame->peaks[0].frequency_hz == layout->frequency_at(30));
    CHECK(frame->waterfall.row_count == 1);

    CHECK(pipeline.take_frame() == nullptr);
}

TEST_CASE("peaks are taken from the steadiest trace", "[pipeline]") {
    const auto layout = test::coarse_layout();
    DisplayPipeline pipeline;
    pipeline.apply({.viewport = {.columns = 80}, .traces = {true, false, true, false}});
    pipeline.begin(layout);

    std::vector<float> power(layout->bin_count, 1e-7F);
    power[30] = 1e-3F;
    sweep(pipeline, power);
    sweep(pipeline, std::vector<float>(layout->bin_count, 1e-7F));
    pipeline.apply({.viewport = {.columns = 80}, .traces = {true, false, true, false}});
    pipeline.flush({});

    const DisplayFrame* frame = pipeline.take_frame();
    REQUIRE(frame != nullptr);
    REQUIRE(frame->peaks.size() == 1);
    CHECK_THAT(frame->peaks.front().level_db, WithinAbs(-30.0, 0.01));
    CHECK_THAT(frame->noise_floor_db, WithinAbs(-70.0, 0.01));
}

TEST_CASE("a frozen display follows the viewport but not the data", "[pipeline]") {
    const auto layout = test::coarse_layout();
    DisplayPipeline pipeline;
    pipeline.begin(layout);
    sweep(pipeline, std::vector<float>(layout->bin_count, 1e-3F));

    DisplaySettings settings{.viewport = {.columns = 64}, .frozen = true};
    pipeline.apply(settings);
    pipeline.flush({});
    sweep(pipeline, std::vector<float>(layout->bin_count, 1.0F));

    const DisplayFrame* frame = pipeline.take_frame();
    REQUIRE(frame != nullptr);
    REQUIRE(trace(*frame, TraceKind::live).size() == 64);
    CHECK_THAT(trace(*frame, TraceKind::live)[5], WithinAbs(-30.0, 0.01));
}

TEST_CASE("a new layout starts from scratch", "[pipeline]") {
    DisplayPipeline pipeline;
    pipeline.apply({.viewport = {}, .traces = {true, false, true, false}});
    pipeline.begin(test::coarse_layout());
    sweep(pipeline, std::vector<float>(80, 1.0F));

    const auto wider = test::coarse_layout({100, 900});
    pipeline.begin(wider);
    sweep(pipeline, std::vector<float>(160, 1e-3F));

    const DisplayFrame* frame = pipeline.take_frame();
    REQUIRE(frame != nullptr);
    CHECK(frame->layout == wider);
    CHECK_THAT(trace(*frame, TraceKind::max_hold)[0], WithinAbs(-30.0, 0.01));
}

TEST_CASE("an interruption keeps what was measured before", "[pipeline]") {
    const auto layout = test::coarse_layout();
    DisplayPipeline pipeline;
    pipeline.apply({.viewport = {}, .traces = {true, false, true, false}});
    pipeline.flush({});
    pipeline.begin(layout);
    sweep(pipeline, std::vector<float>(80, 1.0F));

    pipeline.begin(layout);
    pipeline.apply({.viewport = {.columns = 80}, .traces = {true, false, true, false}});
    sweep(pipeline, std::vector<float>(80, 1e-3F));

    const DisplayFrame* frame = pipeline.take_frame();
    REQUIRE(frame != nullptr);
    CHECK_THAT(trace(*frame, TraceKind::live)[0], WithinAbs(-30.0, 0.01));
    CHECK_THAT(trace(*frame, TraceKind::max_hold)[0], WithinAbs(0.0, 0.01));
}

TEST_CASE("new settings apply to everything after the next beginning", "[pipeline]") {
    SpectrumLayout layout = *test::coarse_layout({90});
    layout.clock_hz = 20e6;
    std::vector<float> power(layout.bin_count, 1e-7F);
    const std::uint32_t harmonic = layout.bin_at(100e6);
    power[harmonic] = 1e-3F;

    DisplayPipeline pipeline;
    const auto level_with = [&](bool reject_spurs) {
        pipeline.apply({.viewport = {.columns = layout.bin_count}, .reject_spurs = reject_spurs});
        pipeline.begin(std::make_shared<const SpectrumLayout>(layout));
        sweep(pipeline, power);
        return trace(*pipeline.take_frame(), TraceKind::live)[harmonic];
    };
    CHECK_THAT(level_with(false), WithinAbs(-30.0, 0.01));
    CHECK_THAT(level_with(true), WithinAbs(-70.0, 0.01));
    CHECK_THAT(level_with(false), WithinAbs(-30.0, 0.01));
}

TEST_CASE("the density is only part of a frame while it is shown", "[pipeline]") {
    const auto layout = test::coarse_layout();
    DisplayPipeline pipeline;
    pipeline.begin(layout);
    for (const bool show_density : {false, true, false}) {
        pipeline.apply({.viewport = {.columns = 40}, .show_density = show_density});
        pipeline.flush({});
        sweep(pipeline, std::vector<float>(layout->bin_count, 1e-3F));
        pipeline.apply({.viewport = {.columns = 40}, .show_density = show_density});
        pipeline.flush({});

        const DensityImage& density = pipeline.take_frame()->density;
        REQUIRE(density.columns == (show_density ? 40 : 0));
        if (show_density) {
            CHECK(density.shades[30 * 40 + 7] == 255);
        }
    }
}

TEST_CASE("frames survive being read while others are written", "[pipeline]") {
    const auto layout = test::coarse_layout();
    DisplayPipeline pipeline;
    pipeline.begin(layout);

    std::atomic<bool> done = false;
    std::thread writer([&] {
        for (int n = 0; n < 2000; ++n) {
            pipeline.restart_traces();
            sweep(pipeline, std::vector<float>(layout->bin_count, n % 2 == 0 ? 1.0F : 1e-3F));
        }
        done = true;
    });

    bool torn = false;
    int frames = 0;
    while (!done || frames == 0) {
        if (const DisplayFrame* frame = pipeline.take_frame()) {
            const auto [low, high] = std::ranges::minmax(trace(*frame, TraceKind::live));
            torn = torn || low != high;
            ++frames;
        }
    }
    writer.join();
    CHECK_FALSE(torn);
}
