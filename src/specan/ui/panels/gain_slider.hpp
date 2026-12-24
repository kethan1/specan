#pragma once

#include <QString>
#include <QWidget>
#include <functional>

namespace specan::ui {

struct GainScale {
    int lowest_db;
    int highest_db;
    int step_db;
};

[[nodiscard]] QString gain_text(int gain_db);

// A slider with its value next to it. Writes to `target_db` and then calls `on_change`.
[[nodiscard]] QWidget* make_gain_slider(const GainScale& scale, int& target_db,
                                        const std::function<void()>& on_change);

} // namespace specan::ui
