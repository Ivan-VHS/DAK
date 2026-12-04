#include "../src/chrono_synapse_desktop.hpp"

#include <QCoreApplication>
#include <QEvent>
#include <QKeyEvent>
#include <QWheelEvent>

#include <cassert>
#include <chrono>
#include <thread>

namespace {
void waitForDispatchInterval()
{
    std::this_thread::sleep_for(std::chrono::milliseconds(3));
}
}

int main(int argc, char **argv)
{
    QCoreApplication application(argc, argv);
    QObject receiver;
    ChronoSynapseDesktopSession session;

    QKeyEvent disabledKey(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier, QStringLiteral("private text"));
    QCoreApplication::sendEvent(&receiver, &disabledKey);
    assert(!session.snapshot().enabled);
    assert(session.snapshot().keyIntervalSamples == 0u);

    assert(session.start());
    QKeyEvent firstKey(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier, QStringLiteral("private text"));
    QCoreApplication::sendEvent(&receiver, &firstKey);
    waitForDispatchInterval();
    QKeyEvent secondKey(QEvent::KeyPress, Qt::Key_B, Qt::NoModifier, QStringLiteral("another secret"));
    QCoreApplication::sendEvent(&receiver, &secondKey);
    assert(session.snapshot().keyIntervalSamples == 1u);
    assert(session.snapshot().lastKeyIntervalUs >= 1000u);

    QWheelEvent firstWheel(QPointF(10.0, 10.0), QPointF(10.0, 10.0),
        QPoint(), QPoint(0, 120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
    QCoreApplication::sendEvent(&receiver, &firstWheel);
    waitForDispatchInterval();
    QWheelEvent secondWheel(QPointF(12.0, 13.0), QPointF(12.0, 13.0),
        QPoint(), QPoint(0, 120), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
    QCoreApplication::sendEvent(&receiver, &secondWheel);
    assert(session.snapshot().scrollIntervalSamples == 1u);

    const auto activeSnapshot = session.snapshot();
    assert(activeSnapshot.enabled);
    assert(activeSnapshot.keyIntervalSamples == 1u);
    assert(activeSnapshot.scrollIntervalSamples == 1u);
    assert(activeSnapshot.pointerActionIntervalSamples == 0u);

    session.stop();
    const auto stoppedSnapshot = session.snapshot();
    assert(!stoppedSnapshot.enabled);
    assert(stoppedSnapshot.keyIntervalSamples == 0u);
    assert(stoppedSnapshot.scrollIntervalSamples == 0u);
    assert(stoppedSnapshot.lastKeyIntervalUs == 0u);

    return 0;
}
