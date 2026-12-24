#include "specan/ui/panels/range_panel.hpp"

#include <QPushButton>
#include <QScrollArea>
#include <algorithm>
#include <utility>

#include "specan/ui/panels/range_list.hpp"

namespace specan::ui {
namespace {

constexpr std::uint64_t MHZ = 1'000'000;

constexpr int VISIBLE_RANGES = 5;

} // namespace

RangePanel::RangePanel(std::vector<FrequencyRange> ranges, const FrequencyRange& full_range,
                       QWidget* parent)
    : Section(tr("Frequency"), parent), ranges_(new RangeList(std::move(ranges))),
      error_(new QLabel(this)) {
    auto* add = new QPushButton(tr("Add range"));
    connect(add, &QPushButton::clicked, this, [this] {
        std::vector<FrequencyRange> extended = ranges_->ranges();
        const std::uint64_t start =
            extended.empty() ? 100 * MHZ : extended.back().stop_hz + 80 * MHZ;
        extended.push_back({start, start + 20 * MHZ});
        ranges_->set_ranges(std::move(extended));
    });
    auto* full = new QPushButton(tr("Full range"));
    connect(full, &QPushButton::clicked, this,
            [this, full_range] { ranges_->set_ranges({full_range}); });

    auto* range_area = make_range_area();
    add_row(range_area);
    add_row(add, full);
    require_radio({range_area, add, full});

    error_->setWordWrap(true);
    error_->hide();
    connect(ranges_, &RangeList::ranges_changed, this, &RangePanel::ranges_changed);
}

// Follows the number of ranges up to a limit, and scrolls beyond it.
QWidget* RangePanel::make_range_area() {
    auto* area = new QScrollArea;
    area->setWidget(ranges_);
    area->setWidgetResizable(true);
    area->setFrameShape(QFrame::NoFrame);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    const auto fit_height = [this, area] {
        const int count = static_cast<int>(ranges_->ranges().size());
        area->setFixedHeight(RangeList::height_of_lines(std::min(count, VISIBLE_RANGES)));
    };
    connect(ranges_, &RangeList::ranges_changed, area, fit_height);
    fit_height();
    return area;
}

const std::vector<FrequencyRange>& RangePanel::ranges() const noexcept {
    return ranges_->ranges();
}

void RangePanel::set_ranges(std::vector<FrequencyRange> ranges) {
    ranges_->set_ranges(std::move(ranges));
}

void RangePanel::set_radio_available(bool available) {
    for (QWidget* control : radio_controls_) {
        control->setEnabled(available);
    }
}

void RangePanel::show_error(const QString& message) {
    error_->setText(tr("Not applied: %1").arg(message));
    error_->setVisible(!message.isEmpty());
}

void RangePanel::require_radio(std::initializer_list<QWidget*> controls) {
    radio_controls_.insert(radio_controls_.end(), controls);
}

void RangePanel::add_error_row() {
    add_row(error_);
}

} // namespace specan::ui
