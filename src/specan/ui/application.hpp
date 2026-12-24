#pragma once

#include <QSettings>
#include <QString>
#include <functional>
#include <memory>

#include "specan/ui/receiver.hpp"

namespace specan::ui {

struct Program {
    // Names the settings, so it must not change.
    QString name;
    // Shown in the title bar and used for the folder with the recordings.
    QString title;
    QString version;
    QString description;
    std::function<std::unique_ptr<Receiver>(SpectrumConsumer& consumer, const QSettings& store,
                                            bool simulate)>
        make_receiver;
};

// Shows the window of a program until it is closed. Returns the exit code.
int run(int argc, char* argv[], const Program& program);

} // namespace specan::ui
