#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

#include "specan/core/filter/spur_filter.hpp"
#include "specan/core/spectrum/spectrum_consumer.hpp"
#include "specan/display/column_reducer.hpp"
#include "specan/display/density_history.hpp"
#include "specan/display/trace_set.hpp"
#include "specan/display/triple_buffer.hpp"
#include "specan/display/viewport.hpp"
#include "specan/display/waterfall_history.hpp"

namespace specan {

struct DisplaySettings {
    Viewport viewport;
    TraceSelection traces{true};
    std::uint32_t average_length = 16;
    double waterfall_rows_per_second = 30.0;
    bool reject_spurs = false;
    bool show_density = false;
    // Ignores new data, but still follows the viewport.
    bool frozen = false;

    friend bool operator==(const DisplaySettings&, const DisplaySettings&) = default;
};

struct Peak {
    double frequency_hz;
    float level_db;
};

// What the screen shows: one entry per pixel column, whatever the resolution of the sweep.
struct DisplayFrame {
    // The level of each column in decibels, or nothing if the trace is not selected.
    using Trace = std::vector<float>;

    std::shared_ptr<const SpectrumLayout> layout;
    Viewport viewport;
    std::array<Trace, TRACE_KINDS> traces;
    std::vector<Peak> peaks;
    float noise_floor_db = 0.0F;
    // Without columns unless it is shown.
    DensityImage density;
    WaterfallImage waterfall;
};

// Turns spectrum updates into frames. The user interface may call apply(), restart_traces() and
// take_frame() from its own thread.
class DisplayPipeline final : public SpectrumConsumer {
  public:
    // `on_frame` runs on the thread that delivers the updates.
    explicit DisplayPipeline(std::function<void()> on_frame = {});

    // Takes effect at the next begin() or flush(). The latter then always publishes a frame.
    void apply(const DisplaySettings& settings);
    void restart_traces();

    // The newest frame, or null if there is none since the last call.
    [[nodiscard]] const DisplayFrame* take_frame() noexcept;

    void begin(std::shared_ptr<const SpectrumLayout> layout) override;
    void update(std::uint32_t first_bin, std::span<const float> power) override;
    void end_sweep(TimePoint time) override;
    void flush(TimePoint time) override;

  private:
    using Clock = std::chrono::steady_clock;

    void adopt_settings();
    void reset_spur_filter();
    void reset_density();
    void rebuild_view();
    void redraw();
    void reduce_changed_columns();
    void publish();
    // The first of these traces that is selected, or the live one.
    [[nodiscard]] TraceKind choose_trace(std::initializer_list<TraceKind> preferred) const;
    [[nodiscard]] std::vector<Peak> find_peaks() const;

    std::function<void()> on_frame_;
    TripleBuffer<DisplayFrame> frames_;

    std::mutex pending_mutex_;
    std::optional<DisplaySettings> pending_settings_;
    bool pending_restart_ = false;

    // Owned by the thread that delivers the updates.
    std::shared_ptr<const SpectrumLayout> layout_;
    DisplaySettings settings_;
    std::optional<SpurFilter> spur_filter_;
    TraceSet traces_;
    WaterfallHistory waterfall_;
    std::optional<DensityHistory> density_;
    ColumnReducer view_;
    std::array<DisplayFrame::Trace, TRACE_KINDS> columns_;
    BinRange changed_bins_{0, 0};
    bool must_publish_ = false;
    Clock::time_point last_publish_;
};

} // namespace specan
