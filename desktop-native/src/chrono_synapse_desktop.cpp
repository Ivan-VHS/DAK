#include "chrono_synapse_desktop.hpp"

#include <QCoreApplication>
#include <QEvent>

#include <algorithm>
#include <cstddef>
#include <cstdint>

ChronoSynapseDesktopSession::~ChronoSynapseDesktopSession()
{
    stop();
}

bool ChronoSynapseDesktopSession::start()
{
    if (enabled_) return true;
    QCoreApplication *application = QCoreApplication::instance();
    if (application == nullptr) return false;

    clear();
    clock_.start();
    enabled_ = true;
    application->installEventFilter(this);
    return true;
}

void ChronoSynapseDesktopSession::stop() noexcept
{
    if (QCoreApplication *application = QCoreApplication::instance()) {
        application->removeEventFilter(this);
    }
    enabled_ = false;
    clear();
}

ChronoSynapseDesktopSession::Snapshot ChronoSynapseDesktopSession::snapshot() const noexcept
{
    Snapshot result{};
    result.enabled = enabled_;
    result.keyIntervalSamples = sampleCount_[0];
    result.scrollIntervalSamples = sampleCount_[1];
    result.pointerActionIntervalSamples = sampleCount_[2];
    result.lastKeyIntervalUs = lastIntervalUs_[0];
    result.lastScrollIntervalUs = lastIntervalUs_[1];
    result.lastPointerActionIntervalUs = lastIntervalUs_[2];
    return result;
}

bool ChronoSynapseDesktopSession::eventFilter(QObject *watched, QEvent *event)
{
    (void)watched;
    if (!enabled_ || event == nullptr || !clock_.isValid()) {
        return QObject::eventFilter(watched, event);
    }

    std::size_t source = sourceCount;
    switch (event->type()) {
    case QEvent::KeyPress:
        source = 0u;
        break;
    case QEvent::Wheel:
        source = 1u;
        break;
    case QEvent::MouseButtonPress:
        source = 2u;
        break;
    default:
        break;
    }

    if (source < sourceCount) {
        const qint64 elapsedNs = clock_.nsecsElapsed();
        if (elapsedNs > 0) {
            recordInterval(source, static_cast<std::uint64_t>(elapsedNs));
        }
    }
    return QObject::eventFilter(watched, event);
}

void ChronoSynapseDesktopSession::recordInterval(
    std::size_t source,
    std::uint64_t timestampNs) noexcept
{
    if (source >= sourceCount) return;
    const std::uint64_t previous = lastTimestampNs_[source];
    lastTimestampNs_[source] = timestampNs;
    if (previous == 0u || timestampNs <= previous) return;

    const std::uint64_t intervalNs = timestampNs - previous;
    if (intervalNs < minIntervalNs || intervalNs > maxIntervalNs) return;

    const std::uint32_t intervalUs = static_cast<std::uint32_t>(intervalNs / 1000u);
    intervalsUs_[source][writeIndex_[source]] = intervalUs;
    writeIndex_[source] = (writeIndex_[source] + 1u) & (ringCapacity - 1u);
    sampleCount_[source] = std::min(sampleCount_[source] + 1u, ringCapacity);
    lastIntervalUs_[source] = intervalUs;
}

void ChronoSynapseDesktopSession::clear() noexcept
{
    lastTimestampNs_.fill(0u);
    writeIndex_.fill(0u);
    sampleCount_.fill(0u);
    lastIntervalUs_.fill(0u);
    for (auto &ring : intervalsUs_) {
        ring.fill(0u);
    }
}
