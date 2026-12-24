#pragma once

#include <QComboBox>
#include <QString>
#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

#include "specan/core/dsp/welch.hpp"
#include "specan/core/dsp/window.hpp"

namespace specan::ui {

template <typename T> using Choices = std::vector<std::pair<QString, T>>;

// A list that writes the chosen value to `target` and then calls `on_change`.
template <typename T>
[[nodiscard]] QComboBox* make_choice(const Choices<T>& choices, T& target,
                                     const std::function<void()>& on_change) {
    auto* box = new QComboBox;
    for (const auto& [text, value] : choices) {
        box->addItem(text);
        if (value == target) {
            box->setCurrentIndex(box->count() - 1);
        }
    }
    QObject::connect(box, &QComboBox::activated, box, [choices, &target, on_change](int index) {
        target = choices[static_cast<std::size_t>(index)].second;
        on_change();
    });
    return box;
}

[[nodiscard]] QComboBox* make_bin_width_choice(double& target_hz,
                                               const std::function<void()>& on_change);
[[nodiscard]] QComboBox* make_window_choice(WindowType& target,
                                            const std::function<void()>& on_change);
[[nodiscard]] QComboBox* make_detector_choice(Detector& target,
                                              const std::function<void()>& on_change);

} // namespace specan::ui
