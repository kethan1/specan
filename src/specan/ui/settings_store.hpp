#pragma once

#include <QSettings>
#include <vector>

#include "specan/core/spectrum/frequency_range.hpp"

// Reads stored values. Those that are missing or that no longer make sense fall back to a default.
namespace specan::ui {

template <typename Enum>
[[nodiscard]] Enum read_enum(const QSettings& store, const char* key, Enum fallback, Enum last) {
    bool ok = false;
    const int value = store.value(key).toInt(&ok);
    return ok && value >= 0 && value <= static_cast<int>(last) ? static_cast<Enum>(value)
                                                               : fallback;
}

[[nodiscard]] double read_number(const QSettings& store, const char* key, double fallback,
                                 double low, double high);

[[nodiscard]] std::vector<FrequencyRange> read_ranges(const QSettings& store, const char* key);
void save_ranges(QSettings& store, const char* key, const std::vector<FrequencyRange>& ranges);

} // namespace specan::ui
