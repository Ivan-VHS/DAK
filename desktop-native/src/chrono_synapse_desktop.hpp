#pragma once

#include <QObject>
#include <QElapsedTimer>

#include <array>
#include <cstddef>
#include <cstdint>

class QEvent;

/**
 * Content-free timing adapter for the DAK Qt application only.
 *
 * It observes event type and a monotonic dispatch timestamp. It never reads
 * key values, text, modifiers, pointer coordinates, wheel deltas or payloads.
 * The adapter is off until the user explicitly starts a session.
 */
class ChronoSynapseDesktopSession final : public QObject {
public:
    static constexpr std::uint32_t ringCapacity = 128u;

    struct Snapshot {
        bool enabled = false;
        std::uint32_t keyIntervalSamples = 0u;
        std::uint32_t scrollIntervalSamples = 0u;
        std::uint32_t pointerActionIntervalSamples = 0u;
        std::uint32_t lastKeyIntervalUs = 0u;
        std::uint32_t lastScrollIntervalUs = 0u;
        std::uint32_t lastPointerActionIntervalUs = 0u;
    };

    ChronoSynapseDesktopSession() = default;
    ~ChronoSynapseDesktopSession() override;

    bool start();
    void stop() noexcept;
    [[nodiscard]] Snapshot snapshot() const noexcept;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    static constexpr std::size_t sourceCount = 3u;
    static constexpr std::uint64_t minIntervalNs = UINT64_C(1000000);
    static constexpr std::uint64_t maxIntervalNs = UINT64_C(2000000000);

    void recordInterval(std::size_t source, std::uint64_t timestampNs) noexcept;
    void clear() noexcept;

    bool enabled_ = false;
    QElapsedTimer clock_;
    std::array<std::uint64_t, sourceCount> lastTimestampNs_{};
    std::array<std::array<std::uint32_t, ringCapacity>, sourceCount> intervalsUs_{};
    std::array<std::uint32_t, sourceCount> writeIndex_{};
    std::array<std::uint32_t, sourceCount> sampleCount_{};
    std::array<std::uint32_t, sourceCount> lastIntervalUs_{};
};
