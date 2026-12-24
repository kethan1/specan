#pragma once

#include <QAction>
#include <QElapsedTimer>
#include <QLabel>
#include <QMainWindow>
#include <QTimer>

#include "specan/ui/plot/view_state.hpp"
#include "specan/ui/session.hpp"
#include "specan/ui/settings.hpp"

namespace specan::ui {

class BandPanel;
class DisplayPanel;
class PlaybackBar;
class SpectrumPlot;
class WaterfallPlot;

// Shows what a receiver or a recording delivers, next to the controls for it.
class MainWindow final : public QMainWindow {
    Q_OBJECT

  public:
    MainWindow(const ReceiverFactory& make_receiver, const Settings& settings,
               QWidget* parent = nullptr);

    [[nodiscard]] const Settings& settings() const noexcept {
        return settings_;
    }
    [[nodiscard]] const Receiver& receiver() const noexcept {
        return session_.receiver();
    }

    void open_recording(const QString& path);

  private:
    void build_tool_bar();
    void build_plots();
    void build_side_bar();
    void build_status_bar();

    void show_frame(const DisplayFrame* frame);
    void show_status();
    void set_status(const QString& text, const QColor& color);
    void show_statistics();
    void show_recording_status();

    void set_running(bool running);
    void follow_receiver();
    void apply_display();
    void show_bands();
    void sweep_visible_range();
    void fit_levels();

    void set_recording(bool recording);
    void choose_recording();
    void close_recording();
    void set_radio_available(bool available);

    Settings settings_;
    ViewState view_;
    Session session_;
    std::shared_ptr<const SpectrumLayout> layout_;
    const DisplayFrame* frame_ = nullptr;

    bool is_running_ = false;
    QAction* run_ = nullptr;
    QWidget* run_button_ = nullptr;
    QAction* hold_ = nullptr;
    QAction* sweep_visible_ = nullptr;
    QAction* show_all_ = nullptr;
    QAction* record_ = nullptr;
    SpectrumPlot* spectrum_ = nullptr;
    WaterfallPlot* waterfall_ = nullptr;
    PlaybackBar* playback_bar_ = nullptr;
    BandPanel* band_panel_ = nullptr;
    DisplayPanel* display_panel_ = nullptr;
    QLabel* status_dot_ = nullptr;
    QLabel* status_ = nullptr;
    QLabel* recording_status_ = nullptr;
    QLabel* statistics_ = nullptr;

    QTimer statistics_timer_;
    QElapsedTimer statistics_clock_;
    QElapsedTimer overload_age_;

    // Whether the receiver was running before a recording was opened.
    bool resume_receiver_ = false;
};

} // namespace specan::ui
