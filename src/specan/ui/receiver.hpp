#pragma once

#include <QObject>
#include <QSettings>
#include <QString>
#include <QWidget>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "specan/core/spectrum/frequency_range.hpp"
#include "specan/core/spectrum/spectrum_consumer.hpp"

namespace specan::ui {

struct ReceiverStatus {
    enum class State {
        stopped,
        // Waiting for a radio that can be used. The text says what is missing.
        searching,
        // From here on, the text describes the radio.
        starting,
        running,
    };

    State state = State::stopped;
    QString text;
};

struct ReceiverStatistics {
    // Includes fractions, since a wide sweep can take longer than the time it is counted in.
    double sweeps = 0.0;
    // How far the strongest signal stayed below the limit of the converter.
    std::optional<double> headroom_db;
    bool is_overloaded = false;
    // Says what was lost on the way, if anything.
    QString loss;
};

// One kind of radio and its controls, which is all that the programs differ in. Belongs to the GUI
// thread, where nothing may wait for the hardware.
class Receiver : public QObject {
    Q_OBJECT

  public:
    using QObject::QObject;

    // What to call the radio in a sentence.
    [[nodiscard]] virtual QString name() const = 0;

    // These two are called once, by the window that is going to own the panels.
    [[nodiscard]] virtual QWidget* make_sweep_panel() = 0;
    [[nodiscard]] virtual QWidget* make_gain_panel() = 0;

    virtual void set_running(bool running) = 0;
    virtual void set_ranges(std::vector<FrequencyRange> ranges) = 0;
    // While a recording is open, only what also applies to that can be changed.
    virtual void set_available(bool available) = 0;
    // Calls the consumer's flush() from its usual thread.
    virtual void refresh() = 0;

    [[nodiscard]] virtual std::shared_ptr<const SpectrumLayout> layout() const = 0;
    // Nothing if the radio listens without gaps.
    [[nodiscard]] virtual std::optional<double> sweep_seconds() const = 0;
    // Whether every other sweep places the tuner differently, as a SpurFilter needs it.
    [[nodiscard]] virtual bool rejects_spurs() const = 0;

    [[nodiscard]] virtual ReceiverStatus status() const = 0;
    // What happened since the last call.
    [[nodiscard]] virtual ReceiverStatistics take_statistics() = 0;

    virtual void save_settings(QSettings& store) const = 0;

  signals:
    void status_changed();
    // Something other than the gain was changed.
    void sweep_changed();
    void gain_changed();
};

// Creates a receiver that feeds the consumer from a thread of its own.
using ReceiverFactory = std::function<std::unique_ptr<Receiver>(SpectrumConsumer& consumer)>;

} // namespace specan::ui
