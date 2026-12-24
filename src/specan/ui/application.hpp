#pragma once

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QSettings>
#include <QString>
#include <functional>
#include <memory>
#include <vector>

#include "specan/ui/receiver.hpp"

namespace specan::ui {

struct Program {
    // Names the settings, so it must not change.
    QString name;
    // Shown in the title bar and used for the folder with the recordings.
    QString title;
    QString version;
    QString description;
    // Options of the command line besides the usual ones and --simulate.
    std::vector<QCommandLineOption> options;
    std::function<std::unique_ptr<Receiver>(SpectrumConsumer& consumer, const QSettings& store,
                                            const QCommandLineParser& arguments)>
        make_receiver;
};

// Asks for a radio that does not exist.
inline constexpr const char* SIMULATE_OPTION = "simulate";

// Shows the window of a program until it is closed. Returns the exit code.
int run(int argc, char* argv[], const Program& program);

} // namespace specan::ui
