#pragma once

#include <QLabel>
#include <vector>

#include "specan/core/spectrum/frequency_range.hpp"
#include "specan/ui/panels/section.hpp"

namespace specan::ui {

class RangeList;

// Chooses the ranges to receive. Programs derive from this to add the settings of their radio.
class RangePanel : public Section {
    Q_OBJECT

  public:
    RangePanel(std::vector<FrequencyRange> ranges, const FrequencyRange& full_range,
               QWidget* parent = nullptr);

    [[nodiscard]] const std::vector<FrequencyRange>& ranges() const noexcept;
    void set_ranges(std::vector<FrequencyRange> ranges);

    // Without a radio, only what also applies to recordings can be changed.
    void set_radio_available(bool available);

    // Says why the last change was not applied. An empty message means that it was.
    void show_error(const QString& message);

  signals:
    void ranges_changed();

  protected:
    // These controls are of no use without a radio.
    void require_radio(std::initializer_list<QWidget*> controls);
    // Makes room for show_error() below everything else.
    void add_error_row();

  private:
    [[nodiscard]] QWidget* make_range_area();

    RangeList* ranges_;
    QLabel* error_;
    std::vector<QWidget*> radio_controls_;
};

} // namespace specan::ui
