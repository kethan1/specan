#pragma once

#include <QLabel>
#include <chrono>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

#include "specan/testing/layouts.hpp"
#include "specan/ui/receiver.hpp"

namespace specan::test {

// Sweeps 20 MHz of quiet spectrum with a single carrier, from a thread of its own.
class ScriptedReceiver final : public ui::Receiver {
  public:
    static constexpr std::uint32_t CARRIER_BIN = 40;

    explicit ScriptedReceiver(SpectrumConsumer& consumer)
        : consumer_(consumer), layout_(coarse_layout()),
          thread_([this](const std::stop_token& stop) { run(stop); }) {}

    void set_layout(std::shared_ptr<const SpectrumLayout> layout) {
        {
            const std::lock_guard lock(mutex_);
            layout_ = std::move(layout);
        }
        emit sweep_changed();
    }
    void set_statistics(const ui::ReceiverStatistics& statistics) {
        statistics_ = statistics;
    }
    [[nodiscard]] bool is_running() const {
        const std::lock_guard lock(mutex_);
        return is_running_;
    }
    [[nodiscard]] bool is_available() const {
        return is_available_;
    }
    [[nodiscard]] const std::vector<FrequencyRange>& requested_ranges() const {
        return requested_ranges_;
    }

    [[nodiscard]] QString name() const override {
        return "test radio";
    }
    [[nodiscard]] QWidget* make_sweep_panel() override {
        return new QLabel("sweep");
    }
    [[nodiscard]] QWidget* make_gain_panel() override {
        return new QLabel("gain");
    }
    void set_running(bool running) override {
        {
            const std::lock_guard lock(mutex_);
            is_running_ = running;
        }
        emit status_changed();
    }
    void set_ranges(std::vector<FrequencyRange> ranges) override {
        requested_ranges_ = std::move(ranges);
    }
    void set_available(bool available) override {
        is_available_ = available;
    }
    void refresh() override {}

    [[nodiscard]] std::shared_ptr<const SpectrumLayout> layout() const override {
        const std::lock_guard lock(mutex_);
        return layout_;
    }
    [[nodiscard]] std::optional<double> sweep_seconds() const override {
        return 0.01;
    }
    [[nodiscard]] bool rejects_spurs() const override {
        return false;
    }
    [[nodiscard]] ui::ReceiverStatus status() const override {
        using State = ui::ReceiverStatus::State;
        return {.state = is_running() ? State::running : State::stopped, .text = "Test radio 1"};
    }
    [[nodiscard]] ui::ReceiverStatistics take_statistics() override {
        return statistics_;
    }
    void save_settings(QSettings& /*store*/) const override {}

  private:
    void run(const std::stop_token& stop) {
        std::shared_ptr<const SpectrumLayout> announced;
        while (!stop.stop_requested()) {
            const auto now = std::chrono::steady_clock::now();
            if (const auto current = layout(); current != announced) {
                announced = current;
                consumer_.begin(current);
            }
            if (is_running()) {
                std::vector<float> power(announced->bin_count, 1e-9F);
                power[CARRIER_BIN] = 1e-3F;
                consumer_.update(0, power);
                consumer_.end_sweep(now);
            }
            consumer_.flush(now);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    }

    SpectrumConsumer& consumer_;
    ui::ReceiverStatistics statistics_;
    std::vector<FrequencyRange> requested_ranges_;
    bool is_available_ = true;

    mutable std::mutex mutex_;
    std::shared_ptr<const SpectrumLayout> layout_;
    bool is_running_ = false;

    std::jthread thread_;
};

} // namespace specan::test
