#include "specan/ui/panels/gain_slider.hpp"

#include <QLabel>
#include <QSlider>

#include "specan/ui/panels/section.hpp"
#include "specan/ui/theme/theme.hpp"

namespace specan::ui {
namespace {

constexpr int WIDEST_VALUE_DB = 88;

} // namespace

QString gain_text(int gain_db) {
    return QObject::tr("%1 dB").arg(gain_db);
}

QWidget* make_gain_slider(const GainScale& scale, int& target_db,
                          const std::function<void()>& on_change) {
    auto* slider = new QSlider(Qt::Horizontal);
    slider->setRange(0, (scale.highest_db - scale.lowest_db) / scale.step_db);
    slider->setPageStep(1);
    slider->setValue((target_db - scale.lowest_db) / scale.step_db);

    auto* value = new QLabel(gain_text(target_db));
    value->setFont(figure_font());
    value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    value->setMinimumWidth(value->fontMetrics().horizontalAdvance(gain_text(WIDEST_VALUE_DB)));

    QObject::connect(slider, &QSlider::valueChanged, value,
                     [scale, &target_db, on_change, value](int steps) {
                         target_db = scale.lowest_db + steps * scale.step_db;
                         value->setText(gain_text(target_db));
                         on_change();
                     });
    return join({slider, value});
}

} // namespace specan::ui
