#pragma once

#include <QCoreApplication>
#include <QElapsedTimer>

namespace specan::test {

// Lets the event loop run until a condition is met. Gives up after five seconds.
template <typename Condition> bool process_events_until(Condition condition) {
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < 5000) {
        if (condition()) {
            return true;
        }
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    }
    return false;
}

} // namespace specan::test
