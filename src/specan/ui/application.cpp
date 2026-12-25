#include "specan/ui/application.hpp"

#include <QApplication>
#include <QSurfaceFormat>

#include "specan/ui/main_window.hpp"
#include "specan/ui/settings.hpp"
#include "specan/ui/theme/theme.hpp"

namespace specan::ui {

int run(int argc, char* argv[], const Program& program) {
    // Without a request, drivers may offer an ancient version that lacks what the shaders need.
    QSurfaceFormat format = QSurfaceFormat::defaultFormat();
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    QSurfaceFormat::setDefaultFormat(format);

    const QApplication app(argc, argv);
    QApplication::setOrganizationName(program.name);
    QApplication::setApplicationName(program.name);
    QApplication::setApplicationDisplayName(program.title);
    QApplication::setApplicationVersion(program.version);
    apply_theme();

    QCommandLineParser parser;
    parser.setApplicationDescription(program.description);
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption({SIMULATE_OPTION, QObject::tr("Use a simulated radio.")});
    for (const QCommandLineOption& option : program.options) {
        parser.addOption(option);
    }
    parser.addPositionalArgument("recording", QObject::tr("Recording to open."), "[recording]");
    parser.process(app);

    QSettings store;
    MainWindow window(
        [&](SpectrumConsumer& consumer) { return program.make_receiver(consumer, store, parser); },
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
