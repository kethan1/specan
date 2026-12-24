#pragma once

#include <QObject>
#include <atomic>
#include <filesystem>
#include <memory>
#include <optional>

#include "specan/display/display_pipeline.hpp"
#include "specan/recording/player.hpp"
#include "specan/recording/recording_tap.hpp"
#include "specan/ui/receiver.hpp"

namespace specan::ui {

// Brings what a receiver or a recording delivers to the GUI thread, which all functions belong to.
class Session final : public QObject {
    Q_OBJECT

  public:
    explicit Session(const ReceiverFactory& make_receiver, QObject* parent = nullptr);
    ~Session() override;

    [[nodiscard]] Receiver& receiver() noexcept {
        return *receiver_;
    }
    [[nodiscard]] const Receiver& receiver() const noexcept {
        return *receiver_;
    }

    void apply(const DisplaySettings& settings);
    void restart_traces();

    // Throws RecordingError if the file cannot be created.
    void start_recording(const std::filesystem::path& path);
    void stop_recording();
    // Nothing if no recording is running.
    [[nodiscard]] std::optional<recording::Recorder::Status> recording_status() const;

    // Shows a recording in place of what is received. Throws RecordingError, and changes
    // nothing, if the file cannot be played.
    void open_recording(const std::filesystem::path& path);
    void close_recording();
    // Null unless a recording is open.
    [[nodiscard]] recording::Player* player() noexcept;

  signals:
    // The frame stays valid until the next one arrives. It is null when there is nothing to show.
    void frame_arrived(const specan::DisplayFrame* frame);

  private:
    struct Playback;

    void announce_frame();
    void deliver_frame();

    std::atomic<bool> frame_is_announced_ = false;
    DisplaySettings settings_;
    DisplayPipeline live_;
    recording::RecordingTap tap_;
    // The threads of these two use everything above.
    std::unique_ptr<Receiver> receiver_;
    std::unique_ptr<Playback> playback_;
};

} // namespace specan::ui
