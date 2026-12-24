#pragma once

#include <QCoreApplication>
#include <QElapsedTimer>

namespace specan::test {

// Lets the event loop run until a condition is met. Gives up after five seconds.
template <typename Condition> bool process_events_until(Condition condition) {
    QElapsedTimer timer;
    timer.start();
    while (!condition() && timer.elapsed() < 5000) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    }
    return condition();
}

} // namespace specan::test
