#include "specan/ui/main_window.hpp"

#include <QDateTime>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMessageBox>
#include <QScrollArea>
#include <QSplitter>
#include <QStandardPaths>
#include <QStatusBar>
#include <QToolBar>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

#include "specan/ui/panels/band_panel.hpp"
#include "specan/ui/panels/display_panel.hpp"
#include "specan/ui/plot/playback_bar.hpp"
#include "specan/ui/plot/plot_text.hpp"
#include "specan/ui/plot/spectrum_plot.hpp"
#include "specan/ui/plot/waterfall_plot.hpp"
#include "specan/ui/theme/colors.hpp"
#include "specan/ui/theme/control_style.hpp"
#include "specan/ui/theme/icons.hpp"
#include "specan/ui/theme/theme.hpp"

namespace specan::ui {
namespace {

using namespace std::chrono_literals;

constexpr auto STATISTICS_INTERVAL = 1s;
constexpr qint64 WARNING_DURATION_MS = 3000;

constexpr int SIDE_BAR_WIDTH = 312;
constexpr int WIDEST_SIDE_BAR = 400;

const QString FILE_SUFFIX = QString(".") + recording::FILE_EXTENSION;

constexpr double LEVEL_HEADROOM_DB = 10.0;
constexpr double LEVEL_STEP_DB = 5.0;

QString recording_directory() {
    return QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
        .filePath(QGuiApplication::applicationDisplayName());
}

std::filesystem::path to_path(const QString& path) {
    return path.toStdU16String();
}

} // namespace

MainWindow::MainWindow(const ReceiverFactory& make_receiver, const Settings& settings,
                       QWidget* parent)
    : QMainWindow(parent), settings_(settings), session_(make_receiver) {
    setWindowTitle(QGuiApplication::applicationDisplayName());
    build_tool_bar();
    build_plots();
    build_side_bar();
    build_status_bar();

    connect(&session_, &Session::frame_arrived, this, &MainWindow::show_frame);
    connect(&session_.receiver(), &Receiver::status_changed, this, &MainWindow::show_status);
    connect(&session_.receiver(), &Receiver::sweep_changed, this, &MainWindow::follow_receiver);
    connect(&session_.receiver(), &Receiver::gain_changed, &session_, &Session::restart_traces);
    connect(&view_, &ViewState::view_changed, this, &MainWindow::apply_display);
    connect(spectrum_, &SpectrumPlot::resized, this, &MainWindow::apply_display);

    show_bands();
    follow_receiver();
    set_running(true);
}

void MainWindow::build_tool_bar() {
    const QString radio = session_.receiver().name();
    auto* bar = addToolBar(tr("Controls"));
    bar->setMovable(false);
    bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    bar->setContextMenuPolicy(Qt::PreventContextMenu);

    run_ = bar->addAction(tr("Run"), this, [this] { set_running(!is_running_); });
    run_->setShortcut(Qt::Key_F5);
    run_->setToolTip(tr("Start or stop the %1 (F5)").arg(radio));
    run_button_ = bar->widgetForAction(run_);

    hold_ = bar->addAction(make_icon(Icon::hold, colors::TEXT), tr("Hold"));
    hold_->setCheckable(true);
    hold_->setShortcut(Qt::Key_F6);
    hold_->setToolTip(tr("Freeze the screen while the %1 keeps running (F6)").arg(radio));
    connect(hold_, &QAction::toggled, this, &MainWindow::apply_display);

    bar->addSeparator();
    record_ = bar->addAction(make_icon(Icon::record, colors::WARNING), tr("Record"));
    record_->setCheckable(true);
    record_->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_R));
    record_->setToolTip(tr("Record the spectrum to a file (Ctrl+R)"));
    connect(record_, &QAction::toggled, this, &MainWindow::set_recording);

    auto* open = bar->addAction(tr("Open recording"), this, &MainWindow::choose_recording);
    open->setShortcut(QKeySequence::Open);

    auto* spacer = new QWidget;
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    bar->addWidget(spacer);

    sweep_visible_ = bar->addAction(tr("Sweep visible"), this, &MainWindow::sweep_visible_range);
    sweep_visible_->setShortcut(Qt::Key_F8);
    sweep_visible_->setToolTip(tr("Sweep only what is on the screen (F8)"));

    show_all_ = bar->addAction(tr("Show all"), &view_, &ViewState::reset);
    show_all_->setShortcut(Qt::Key_F7);
    show_all_->setToolTip(tr("Undo all zooming (F7, or double-click a plot)"));
}

void MainWindow::build_plots() {
    spectrum_ = new SpectrumPlot(view_);
    waterfall_ = new WaterfallPlot(view_);

    auto* plots = new QSplitter(Qt::Vertical);
    plots->setChildrenCollapsible(false);
    plots->addWidget(spectrum_);
    plots->addWidget(waterfall_);
    plots->setStretchFactor(0, 1);
    plots->setStretchFactor(1, 1);

    playback_bar_ = new PlaybackBar;
    connect(playback_bar_, &PlaybackBar::close_requested, this, &MainWindow::close_recording);

    auto* stage = new QWidget;
    auto* layout = new QVBoxLayout(stage);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(plots, 1);
    layout->addWidget(playback_bar_);

    auto* columns = new QSplitter(Qt::Horizontal);
    columns->setChildrenCollapsible(false);
    columns->addWidget(stage);
    columns->setStretchFactor(0, 1);
    setCentralWidget(columns);
}

void MainWindow::build_side_bar() {
    display_panel_ = new DisplayPanel(settings_);
    band_panel_ = new BandPanel(settings_.region, settings_.bands);

    connect(band_panel_, &BandPanel::scan_requested, &session_.receiver(), &Receiver::set_ranges);
    connect(band_panel_, &BandPanel::selection_changed, this, &MainWindow::show_bands);
    connect(display_panel_, &DisplayPanel::settings_changed, this, &MainWindow::apply_display);
    connect(display_panel_, &DisplayPanel::restart_requested, &session_, &Session::restart_traces);
    connect(display_panel_, &DisplayPanel::auto_scale_requested, this, &MainWindow::fit_levels);

    auto* panels = new QWidget;
    auto* layout = new QVBoxLayout(panels);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(session_.receiver().make_sweep_panel());
    layout->addWidget(band_panel_);
    layout->addWidget(session_.receiver().make_gain_panel());
    layout->addWidget(display_panel_);
    layout->addStretch();

    auto* side_bar = new QScrollArea;
    side_bar->setWidgetResizable(true);
    side_bar->setFrameShape(QFrame::NoFrame);
    side_bar->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    side_bar->setWidget(panels);
    side_bar->setMinimumWidth(SIDE_BAR_WIDTH);
    side_bar->setMaximumWidth(WIDEST_SIDE_BAR);
    QPalette palette = side_bar->palette();
    palette.setColor(QPalette::Window, colors::PANEL);
    side_bar->setPalette(palette);

    static_cast<QSplitter*>(centralWidget())->addWidget(side_bar);
}

void MainWindow::build_status_bar() {
    status_dot_ = new QLabel;
    status_ = new QLabel;
    recording_status_ = new QLabel;
    statistics_ = new QLabel;
    recording_status_->setFont(figure_font());
    statistics_->setFont(figure_font());

    statusBar()->setSizeGripEnabled(false);
    statusBar()->setContentsMargins(16, 4, 16, 4);
    statusBar()->addWidget(status_dot_);
    statusBar()->addWidget(status_, 1);
    statusBar()->addPermanentWidget(recording_status_);
    statusBar()->addPermanentWidget(statistics_);

    statistics_clock_.start();
    connect(&statistics_timer_, &QTimer::timeout, this, &MainWindow::show_statistics);
    connect(&statistics_timer_, &QTimer::timeout, this, &MainWindow::show_recording_status);
    statistics_timer_.start(STATISTICS_INTERVAL);
}

void MainWindow::show_frame(const DisplayFrame* frame) {
    frame_ = frame;
    spectrum_->set_frame(frame);
    waterfall_->set_frame(frame);
}

void MainWindow::show_status() {
    if (session_.player() != nullptr) {
        return;
    }
    const ReceiverStatus status = session_.receiver().status();
    switch (status.state) {
    case ReceiverStatus::State::stopped:
        set_status(tr("Stopped"), colors::MUTED_TEXT);
        break;
    case ReceiverStatus::State::searching:
        set_status(status.text, colors::WARNING);
        break;
    case ReceiverStatus::State::starting:
        set_status(tr("Starting %1").arg(status.text), colors::MUTED_TEXT);
        break;
    case ReceiverStatus::State::running:
        set_status(status.text, colors::RUNNING);
        break;
    }
}

void MainWindow::set_status(const QString& text, const QColor& color) {
    status_dot_->setPixmap(make_dot(color).pixmap(QSize(16, 16), devicePixelRatioF()));
    status_->setText(text);
}

void MainWindow::show_statistics() {
    const double seconds = static_cast<double>(statistics_clock_.restart()) / 1e3;
    const ReceiverStatistics statistics = session_.receiver().take_statistics();
    if (statistics.is_overloaded && is_running_) {
        overload_age_.start();
    }
    const bool is_overloaded =
        overload_age_.isValid() && !overload_age_.hasExpired(WARNING_DURATION_MS);
    spectrum_->set_warning(is_overloaded ? tr("Overload, lower the gain") : QString());
    if (statistics.sweeps == 0.0 || !is_running_) {
        statistics_->clear();
        return;
    }

    QStringList items;
    if (!statistics.loss.isEmpty()) {
        items.append(statistics.loss);
    }
    if (statistics.headroom_db) {
        items.append(tr("%1 dB headroom").arg(*statistics.headroom_db, 2, 'f', 0));
    }
    items.append(tr("%1 sweeps/s").arg(statistics.sweeps / seconds, 6, 'f', 1));
    statistics_->setText(items.join("   "));
}

void MainWindow::set_running(bool running) {
    is_running_ = running;
    session_.receiver().set_running(running);

    // Starting is the main thing to do while nothing runs. Stopping is not.
    run_->setText(running ? tr("Stop") : tr("Run"));
    run_->setIcon(running ? make_icon(Icon::stop, colors::TEXT)
                          : make_icon(Icon::run, colors::ON_ACCENT));
    run_button_->setProperty(ControlStyle::PRIMARY, !running);
    run_button_->update();
    if (!running) {
        overload_age_.invalidate();
        spectrum_->set_warning({});
        statistics_->clear();
    }
}

void MainWindow::follow_receiver() {
    const auto previous_layout = std::exchange(layout_, session_.receiver().layout());
    const auto sweep_seconds = session_.receiver().sweep_seconds();
    spectrum_->set_sweep_time(sweep_seconds ? duration_text(*sweep_seconds) : tr("real time"));

    hold_->setChecked(false);
    if (previous_layout && !layout_->covers_same_bands(*previous_layout)) {
        view_.reset();
    }
    apply_display();
}

void MainWindow::apply_display() {
    session_.apply({
        .viewport = {.left = view_.left(),
                     .right = view_.right(),
                     .columns = static_cast<std::uint32_t>(spectrum_->column_count())},
        .traces = settings_.traces,
        .average_length = settings_.average_length,
        .waterfall_rows_per_second = settings_.waterfall_rows_per_second,
        .reject_spurs = session_.receiver().rejects_spurs(),
        .show_density = settings_.show_density,
        .frozen = hold_->isChecked(),
    });
    spectrum_->set_levels(settings_.levels);
    spectrum_->set_peaks_visible(settings_.show_peaks);
    spectrum_->set_palette(settings_.palette);
    waterfall_->set_levels(settings_.levels);
    waterfall_->set_palette(settings_.palette);
    sweep_visible_->setEnabled(view_.is_zoomed() && session_.player() == nullptr);
    show_all_->setEnabled(view_.is_zoomed());
}

void MainWindow::show_bands() {
    settings_.region = band_panel_->region();
    settings_.bands = band_panel_->selection();
    spectrum_->set_bands(find_bands(settings_.region, settings_.bands));
}

void MainWindow::sweep_visible_range() {
    const double first_bin = view_.left() * layout_->bin_count;
    const double last_bin = view_.right() * layout_->bin_count - 1.0;

    std::vector<FrequencyRange> ranges;
    for (const Band& band : layout_->bands) {
        const double first = std::max(first_bin, double(band.first_bin));
        const double last = std::min(last_bin, double(band.first_bin) + band.bin_count - 1.0);
        if (first < last) {
            ranges.push_back({static_cast<std::uint64_t>(layout_->frequency_at(first)),
                              static_cast<std::uint64_t>(layout_->frequency_at(last))});
        }
    }
    if (!ranges.empty()) {
        session_.receiver().set_ranges(std::move(ranges));
    }
}

void MainWindow::fit_levels() {
    if (frame_ == nullptr) {
        return;
    }
    double lowest = std::numeric_limits<double>::max();
    double highest = std::numeric_limits<double>::lowest();
    for (const DisplayFrame::Trace& trace : frame_->traces) {
        if (!trace.empty()) {
            lowest = std::min<double>(lowest, std::ranges::min(trace));
            highest = std::max<double>(highest, std::ranges::max(trace));
        }
    }
    if (lowest > highest) {
        return;
    }

    settings_.levels.bottom_db =
        std::max(-200.0, std::floor((lowest - LEVEL_HEADROOM_DB) / LEVEL_STEP_DB) * LEVEL_STEP_DB);
    settings_.levels.top_db =
        std::ceil((highest + LEVEL_HEADROOM_DB) / LEVEL_STEP_DB) * LEVEL_STEP_DB;
    display_panel_->set_levels(settings_.levels);
    apply_display();
}

void MainWindow::set_recording(bool recording) {
    if (!recording) {
        session_.stop_recording();
        recording_status_->clear();
        return;
    }

    const QDir directory(recording_directory());
    const QString name = QDateTime::currentDateTime().toString("yyyy-MM-dd HH-mm-ss");
    try {
        directory.mkpath(".");
        session_.start_recording(to_path(directory.filePath(name + FILE_SUFFIX)));
        recording_status_->setToolTip(directory.path());
        show_recording_status();
    } catch (const recording::RecordingError& error) {
        record_->setChecked(false);
        QMessageBox::warning(this, tr("Record"), QString::fromStdString(error.what()));
    }
}

void MainWindow::show_recording_status() {
    const auto status = session_.recording_status();
    if (!status) {
        return;
    }
    if (status->has_failed) {
        record_->setChecked(false);
        QMessageBox::warning(this, tr("Record"),
                             tr("The recording has stopped because it could not be written. "
                                "Is the disk full?"));
        return;
    }
    const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(status->length).count();
    recording_status_->setText(
        tr("Recording %1:%2, %3")
            .arg(seconds / 60)
            .arg(seconds % 60, 2, 10, QChar('0'))
            .arg(locale().formattedDataSize(static_cast<qint64>(status->bytes), 1,
                                            QLocale::DataSizeSIFormat)));
}

void MainWindow::choose_recording() {
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Open recording"), recording_directory(), tr("Recordings (*%1)").arg(FILE_SUFFIX));
    if (!path.isEmpty()) {
        open_recording(path);
    }
}

void MainWindow::open_recording(const QString& path) {
    const bool was_playing = session_.player() != nullptr;
    playback_bar_->detach();
    try {
        session_.open_recording(to_path(path));
    } catch (const recording::RecordingError& error) {
        QMessageBox::warning(this, tr("Open recording"), QString::fromStdString(error.what()));
        if (was_playing) {
            playback_bar_->attach(session_.player());
        }
        return;
    }

    if (!was_playing) {
        resume_receiver_ = is_running_;
        record_->setChecked(false);
        hold_->setChecked(false);
        set_running(false);
        set_radio_available(false);
    }
    view_.reset();
    playback_bar_->attach(session_.player());

    const auto recorded_at = session_.player()->started_at().time_since_epoch();
    const auto date = QDateTime::fromMSecsSinceEpoch(
        std::chrono::duration_cast<std::chrono::milliseconds>(recorded_at).count());
    set_status(tr("%1, recorded on %2")
                   .arg(QFileInfo(path).fileName(), locale().toString(date, QLocale::ShortFormat)),
               colors::DATA);
    spectrum_->set_sweep_time({});
}

void MainWindow::close_recording() {
    playback_bar_->detach();
    session_.close_recording();
    set_radio_available(true);
    view_.reset();
    show_status();
    follow_receiver();
    set_running(resume_receiver_);
}

void MainWindow::set_radio_available(bool available) {
    for (QAction* action : {run_, hold_, record_}) {
        action->setEnabled(available);
    }
    session_.receiver().set_available(available);
    band_panel_->set_radio_available(available);
    apply_display();
}

} // namespace specan::ui
