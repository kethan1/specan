#include "specan/ui/panels/choice.hpp"

#include <algorithm>
#include <array>

#include "specan/core/text/frequency_text.hpp"

namespace specan::ui {
namespace {

constexpr std::array BIN_WIDTHS{500.0, 1e3, 2.5e3, 5e3, 10e3, 25e3, 50e3, 100e3, 250e3, 500e3};

} // namespace

QComboBox* make_bin_width_choice(double& target_hz, const std::function<void()>& on_change) {
    std::vector<double> widths(BIN_WIDTHS.begin(), BIN_WIDTHS.end());
    if (std::ranges::find(widths, target_hz) == widths.end()) {
        widths.push_back(target_hz);
    }
    Choices<double> choices;
    for (const double width : widths) {
        choices.emplace_back(QString::fromStdString(format_frequency(width)), width);
    }
    return make_choice(choices, target_hz, on_change);
}

QComboBox* make_window_choice(WindowType& target, const std::function<void()>& on_change) {
    return make_choice<WindowType>({{QObject::tr("Hann"), WindowType::hann},
                                    {QObject::tr("Blackman-Harris"), WindowType::blackman_harris},
                                    {QObject::tr("Flat top"), WindowType::flat_top},
                                    {QObject::tr("Rectangular"), WindowType::rectangular}},
                                   target, on_change);
}

QComboBox* make_detector_choice(Detector& target, const std::function<void()>& on_change) {
    return make_choice<Detector>(
        {{QObject::tr("Average"), Detector::average}, {QObject::tr("Peak"), Detector::peak}},
        target, on_change);
}

} // namespace specan::ui
