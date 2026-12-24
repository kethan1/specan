#include "specan/ui/panels/display_panel.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <cmath>

#include "specan/ui/theme/colors.hpp"
#include "specan/ui/theme/icons.hpp"

namespace specan::ui {
namespace {

constexpr int SMALLEST_LEVEL_SPAN_DB = 10;

} // namespace

DisplayPanel::DisplayPanel(Settings& settings, QWidget* parent)
    : Section(tr("Display"), parent), settings_(settings) {
    add_row(make_trace_switch(TraceKind::live, tr("Live")),
            make_trace_switch(TraceKind::average, tr("Average")));
    add_row(make_trace_switch(TraceKind::max_hold, tr("Max hold")),
            make_trace_switch(TraceKind::min_hold, tr("Min hold")));

    auto* average = new QSpinBox;
    average->setRange(1, 10'000);
    average->setSuffix(tr(" sweeps"));
    average->setValue(static_cast<int>(settings_.average_length));
    connect(average, &QSpinBox::valueChanged, this, [this](int sweeps) {
        settings_.average_length = static_cast<std::uint32_t>(sweeps);
        emit settings_changed();
    });
    auto* restart = new QPushButton(tr("Restart"));
    restart->setToolTip(tr("Starts averages and holds over"));
    connect(restart, &QPushButton::clicked, this, &DisplayPanel::restart_requested);
    add_row(tr("Average over"), join({average, restart}));

    add_row(tr("Levels, dB"), make_levels());

    auto* palette = new QComboBox;
    for (const Palette choice : PALETTES) {
        palette->addItem(palette_name(choice));
    }
    palette->setCurrentIndex(static_cast<int>(settings_.palette));
    connect(palette, &QComboBox::activated, this, [this](int index) {
        settings_.palette = PALETTES[static_cast<std::size_t>(index)];
        emit settings_changed();
    });
    auto* speed = new QSpinBox;
    speed->setRange(1, 60);
    speed->setSuffix(tr(" rows/s"));
    speed->setValue(static_cast<int>(std::lround(settings_.waterfall_rows_per_second)));
    connect(speed, &QSpinBox::valueChanged, this, [this](int rows) {
        settings_.waterfall_rows_per_second = rows;
        emit settings_changed();
    });
    add_row(tr("Waterfall"), join({palette, speed}));

    auto* density = make_switch(tr("Density"), settings_.show_density);
    density->setToolTip(tr("Shows how often each level occurs, which reveals signals that take "
                           "turns on a frequency."));
    add_row(make_switch(tr("Label peaks"), settings_.show_peaks), density);
}

QCheckBox* DisplayPanel::make_switch(const QString& name, bool& target) {
    auto* box = new QCheckBox(name);
    box->setChecked(target);
    connect(box, &QCheckBox::toggled, this, [this, &target](bool checked) {
        target = checked;
        emit settings_changed();
    });
    return box;
}

QWidget* DisplayPanel::make_trace_switch(TraceKind kind, const QString& name) {
    auto* box = make_switch(name, settings_.traces[static_cast<std::size_t>(kind)]);
    add_swatch(*box, colors::trace(kind));
    return box;
}

QSpinBox* DisplayPanel::make_level_box() {
    auto* box = new QSpinBox;
    box->setRange(-200, 50);
    box->setSingleStep(5);
    connect(box, &QSpinBox::valueChanged, this, [this] {
        const LevelRange levels{double(bottom_->value()), double(top_->value())};
        if (levels.top_db - levels.bottom_db >= SMALLEST_LEVEL_SPAN_DB) {
            settings_.levels = levels;
            emit settings_changed();
        }
    });
    return box;
}

QWidget* DisplayPanel::make_levels() {
    bottom_ = make_level_box();
    top_ = make_level_box();
    set_levels(settings_.levels);

    auto* fit = new QPushButton(tr("Fit"));
    fit->setToolTip(tr("Fits the levels to the spectrum on the screen."));
    connect(fit, &QPushButton::clicked, this, &DisplayPanel::auto_scale_requested);

    auto* range = new QWidget;
    auto* layout = new QHBoxLayout(range);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(4);
    layout->addWidget(bottom_, 1);
    layout->addWidget(new QLabel(QStringLiteral("–")));
    layout->addWidget(top_, 1);
    return join({range, fit});
}

void DisplayPanel::set_levels(const LevelRange& levels) {
    const QSignalBlocker bottom_blocker(bottom_);
    const QSignalBlocker top_blocker(top_);
    bottom_->setValue(static_cast<int>(std::lround(levels.bottom_db)));
    top_->setValue(static_cast<int>(std::lround(levels.top_db)));
}

} // namespace specan::ui
