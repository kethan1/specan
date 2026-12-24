#include "specan/ui/application.hpp"

#include <QApplication>
#include <QCommandLineParser>

#include "specan/ui/main_window.hpp"
#include "specan/ui/settings.hpp"
#include "specan/ui/theme/theme.hpp"

namespace specan::ui {

int run(int argc, char* argv[], const Program& program) {
    const QApplication app(argc, argv);
    QApplication::setOrganizationName(program.name);
    QApplication::setApplicationName(program.name);
    QApplication::setApplicationDisplayName(program.title);
    QApplication::setApplicationVersion(program.version);
    apply_theme();

    const QCommandLineOption simulate("simulate", QObject::tr("Use a simulated radio."));
    QCommandLineParser parser;
    parser.setApplicationDescription(program.description);
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption(simulate);
    parser.addPositionalArgument("recording", QObject::tr("Recording to open."), "[recording]");
    parser.process(app);

    QSettings store;
    MainWindow window(
        [&](SpectrumConsumer& consumer) {
            return program.make_receiver(consumer, store, parser.isSet(simulate));
        },
        load_settings(store));
    window.resize(1280, 800);
    window.showMaximized();
    if (!parser.positionalArguments().isEmpty()) {
        window.open_recording(parser.positionalArguments().first());
    }

    const int result = QApplication::exec();
    save_settings(store, window.settings());
    window.receiver().save_settings(store);
    return result;
}

} // namespace specan::ui
