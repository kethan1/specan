#include "specan/ui/settings_store.hpp"

#include <QStringList>

namespace specan::ui {

double read_number(const QSettings& store, const char* key, double fallback, double low,
                   double high) {
    bool ok = false;
    const double value = store.value(key).toDouble(&ok);
    return ok && value >= low && value <= high ? value : fallback;
}

std::vector<FrequencyRange> read_ranges(const QSettings& store, const char* key) {
    std::vector<FrequencyRange> ranges;
    for (const QString& text : store.value(key).toStringList()) {
        ranges.push_back(
            {text.section(':', 0, 0).toULongLong(), text.section(':', 1, 1).toULongLong()});
    }
    return ranges;
}

void save_ranges(QSettings& store, const char* key, const std::vector<FrequencyRange>& ranges) {
    QStringList texts;
    for (const FrequencyRange& range : ranges) {
        texts.append(QString("%1:%2").arg(range.start_hz).arg(range.stop_hz));
    }
    store.setValue(key, texts);
}

} // namespace specan::ui
