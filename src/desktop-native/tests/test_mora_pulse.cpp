#include "mora_pulse.hpp"

#include <QApplication>

#include <cstdio>

namespace {

bool check(bool condition, const char *message)
{
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        return false;
    }
    return true;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    constexpr qint64 gib = static_cast<qint64>(1024) * 1024 * 1024;
    bool passed = true;

    const MoraPulseSnapshot healthy = makeMoraPulseSnapshot(
        100 * gib, 40 * gib, QStringLiteral("Test OS"),
        QStringLiteral("Test Kernel"), QStringLiteral("x86_64"), 8);
    passed &= check(healthy.rootFreePercent == 40, "free-space percentage is calculated");
    passed &= check(healthy.tone == MoraPulseTone::Healthy, "healthy threshold is classified");

    const MoraPulseSnapshot warning = makeMoraPulseSnapshot(
        100 * gib, 15 * gib, QStringLiteral("Test OS"),
        QStringLiteral("Test Kernel"), QStringLiteral("x86_64"), 8);
    passed &= check(warning.tone == MoraPulseTone::Warning, "15 percent free is a warning");

    const MoraPulseSnapshot critical = makeMoraPulseSnapshot(
        100 * gib, 5 * gib, QStringLiteral("Test OS"),
        QStringLiteral("Test Kernel"), QStringLiteral("x86_64"), 8);
    passed &= check(critical.tone == MoraPulseTone::Critical, "5 percent free is critical");

    const MoraPulseSnapshot unknown = makeMoraPulseSnapshot(
        0, -1, QStringLiteral("Test OS"),
        QStringLiteral("Test Kernel"), QStringLiteral("x86_64"), 8);
    passed &= check(unknown.rootFreePercent == -1, "unavailable storage remains unknown");
    passed &= check(unknown.tone == MoraPulseTone::Neutral, "unknown storage is not reported as healthy");

    const MoraPulseSnapshot clamped = makeMoraPulseSnapshot(
        100, 200, QStringLiteral("Test OS"),
        QStringLiteral("Test Kernel"), QStringLiteral("x86_64"), 8);
    passed &= check(clamped.rootFreePercent == 100, "free space cannot exceed total capacity");

    MoraPulseButton button;
    button.setSnapshot(warning);
    passed &= check(button.text().contains(QStringLiteral("15% FREE")),
                    "button exposes the measured host free-space value");
    passed &= check(button.property("pulseTone").toString() == QStringLiteral("warning"),
                    "button exposes the semantic warning state");
    passed &= check(button.toolTip().contains(QStringLiteral("HOST PREVIEW")),
                    "tooltip identifies the session as a host preview");
    passed &= check(button.toolTip().contains(QStringLiteral("NOT ATTACHED")),
                    "tooltip does not claim unavailable native providers are connected");

    if (!passed) {
        return 1;
    }

    std::puts("Mora Pulse tests passed.");
    return 0;
}
