#include "musical_time.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ventu::music {
namespace {
constexpr double kMinimumTempo = 20.0;
constexpr double kMaximumTempo = 400.0;

bool supportedDenominator(unsigned denominator) noexcept {
    return denominator == 1u || denominator == 2u || denominator == 4u
        || denominator == 8u || denominator == 16u;
}

std::uint64_t ticksPerBeat(const MeterPoint& meter) noexcept {
    return (TicksPerQuarter * 4u) / meter.denominator;
}

std::uint64_t ticksPerBar(const MeterPoint& meter) noexcept {
    return ticksPerBeat(meter) * meter.numerator;
}

std::size_t tempoCount(const MusicalTimeline& project) noexcept {
    return project.tempoMap.empty() ? 1u : project.tempoMap.size();
}

TempoPoint tempoAt(const MusicalTimeline& project, std::size_t index) noexcept {
    return project.tempoMap.empty() ? TempoPoint{0u, project.fallbackTempo} : project.tempoMap[index];
}

std::size_t meterCount(const MusicalTimeline& project) noexcept {
    return project.meterMap.empty() ? 1u : project.meterMap.size();
}

MeterPoint meterAt(const MusicalTimeline& project, std::size_t index) noexcept {
    return project.meterMap.empty()
        ? MeterPoint{0u, project.fallbackNumerator, project.fallbackDenominator}
        : project.meterMap[index];
}

bool validSectionKind(SectionKind kind) noexcept {
    switch (kind) {
    case SectionKind::Intro:
    case SectionKind::Theme:
    case SectionKind::Build:
    case SectionKind::Impact:
    case SectionKind::Break:
    case SectionKind::Finale:
    case SectionKind::Outro:
    case SectionKind::Custom:
        return true;
    }
    return false;
}

bool checkedAdd(std::uint64_t left, std::uint64_t right,
                std::uint64_t& result) noexcept {
    if (right > std::numeric_limits<std::uint64_t>::max() - left) return false;
    result = left + right;
    return true;
}

bool tickToFrameValidated(const MusicalTimeline& project, std::uint64_t tick,
                          std::uint64_t& frame, std::string& error) {
    long double seconds = 0.0L;
    const std::size_t count = tempoCount(project);
    for (std::size_t index = 0u; index < count; ++index) {
        const TempoPoint tempo = tempoAt(project, index);
        const std::uint64_t segmentEnd = index + 1u < count
            ? tempoAt(project, index + 1u).tick : MaxTimelineTicks;
        if (tick <= tempo.tick) break;
        const std::uint64_t end = std::min(tick, segmentEnd);
        const std::uint64_t span = end - tempo.tick;
        seconds += static_cast<long double>(span) * 60.0L
            / (static_cast<long double>(tempo.bpm) * static_cast<long double>(TicksPerQuarter));
        if (tick <= segmentEnd) break;
    }
    const long double frames = seconds * static_cast<long double>(project.sampleRate);
    if (!std::isfinite(frames) || frames < 0.0L
        || frames > static_cast<long double>(std::numeric_limits<std::uint64_t>::max()) - 0.5L) {
        error = "musical tick-to-frame conversion overflowed.";
        return false;
    }
    frame = static_cast<std::uint64_t>(std::floor(frames + 0.5L));
    error.clear();
    return true;
}

bool meterSegmentForBar(const MusicalTimeline& project, std::uint64_t requestedBar,
                        std::size_t& selectedIndex, std::uint64_t& selectedStartBar,
                        std::string& error) {
    selectedIndex = 0u;
    selectedStartBar = 1u;
    const std::size_t count = meterCount(project);
    for (std::size_t index = 1u; index < count; ++index) {
        const MeterPoint previous = meterAt(project, index - 1u);
        const MeterPoint current = meterAt(project, index);
        const std::uint64_t spanBars = (current.tick - previous.tick) / ticksPerBar(previous);
        std::uint64_t candidateStartBar = 0u;
        if (!checkedAdd(selectedStartBar, spanBars, candidateStartBar)) {
            error = "time-signature bar index overflowed.";
            return false;
        }
        if (requestedBar < candidateStartBar) break;
        selectedStartBar = candidateStartBar;
        selectedIndex = index;
    }
    error.clear();
    return true;
}
} // namespace

bool validate(const MusicalTimeline& project, std::string& error) {
    error.clear();
    if (project.sampleRate < 8000u || project.sampleRate > 192000u) {
        error = "timeline sample rate must be between 8000 and 192000 Hz.";
        return false;
    }
    if (project.tempoMap.size() > MaxTempoChanges) {
        error = "tempo map exceeds the change limit.";
        return false;
    }
    if (project.tempoMap.empty()) {
        if (!std::isfinite(project.fallbackTempo) || project.fallbackTempo < kMinimumTempo
            || project.fallbackTempo > kMaximumTempo) {
            error = "fallback tempo must be finite and between 20 and 400 BPM.";
            return false;
        }
    } else {
        if (project.tempoMap.front().tick != 0u) {
            error = "tempo map must start at tick zero.";
            return false;
        }
        for (std::size_t index = 0u; index < project.tempoMap.size(); ++index) {
            const TempoPoint& point = project.tempoMap[index];
            if (point.tick >= MaxTimelineTicks || !std::isfinite(point.bpm)
                || point.bpm < kMinimumTempo || point.bpm > kMaximumTempo
                || (index != 0u && point.tick <= project.tempoMap[index - 1u].tick)) {
                error = "tempo points must be ordered, bounded and within the timeline.";
                return false;
            }
        }
    }

    if (project.meterMap.size() > MaxMeterChanges) {
        error = "time-signature map exceeds the change limit.";
        return false;
    }
    if (project.meterMap.empty()) {
        if (project.fallbackNumerator == 0u || project.fallbackNumerator > 32u
            || !supportedDenominator(project.fallbackDenominator)) {
            error = "fallback time signature is unsupported.";
            return false;
        }
    } else {
        if (project.meterMap.front().tick != 0u) {
            error = "time-signature map must start at tick zero.";
            return false;
        }
        for (std::size_t index = 0u; index < project.meterMap.size(); ++index) {
            const MeterPoint& point = project.meterMap[index];
            if (point.tick >= MaxTimelineTicks || point.numerator == 0u
                || point.numerator > 32u || !supportedDenominator(point.denominator)) {
                error = "time-signature point contains an unsupported value or position.";
                return false;
            }
            if (index != 0u) {
                const MeterPoint& previous = project.meterMap[index - 1u];
                if (point.tick <= previous.tick
                    || (point.tick - previous.tick) % ticksPerBar(previous) != 0u) {
                    error = "time-signature changes must occur on a previous-meter bar boundary.";
                    return false;
                }
            }
        }
    }

    if (project.sections.size() > MaxSectionMarkers) {
        error = "section marker count exceeds the project limit.";
        return false;
    }
    std::uint64_t previousSectionTick = 0u;
    bool firstSection = true;
    for (const SectionMarker& marker : project.sections) {
        if (marker.tick >= MaxTimelineTicks || !validSectionKind(marker.kind)
            || marker.label.empty() || marker.label.size() > 128u
            || marker.label.find_first_of("\r\n\t") != std::string::npos
            || (!firstSection && marker.tick <= previousSectionTick)) {
            error = "section markers must be strictly ordered and contain valid positions, kinds and labels.";
            return false;
        }
        previousSectionTick = marker.tick;
        firstSection = false;
    }
    return true;
}

bool tickToFrame(const MusicalTimeline& project, std::uint64_t tick,
                 std::uint64_t& frame, std::string& error) {
    if (!validate(project, error)) return false;
    if (tick > MaxTimelineTicks) {
        error = "musical tick lies beyond the supported timeline.";
        return false;
    }
    return tickToFrameValidated(project, tick, frame, error);
}

bool frameToTick(const MusicalTimeline& project, std::uint64_t frame,
                 std::uint64_t& tick, std::string& error) {
    if (!validate(project, error)) return false;
    std::uint64_t endFrame = 0u;
    if (!tickToFrameValidated(project, MaxTimelineTicks, endFrame, error)) return false;
    if (frame > endFrame) {
        error = "audio frame lies beyond the supported musical timeline.";
        return false;
    }
    if (frame == endFrame) {
        tick = MaxTimelineTicks;
        error.clear();
        return true;
    }

    const long double targetSeconds = static_cast<long double>(frame)
        / static_cast<long double>(project.sampleRate);
    long double segmentStartSeconds = 0.0L;
    const std::size_t count = tempoCount(project);
    for (std::size_t index = 0u; index < count; ++index) {
        const TempoPoint tempo = tempoAt(project, index);
        const std::uint64_t segmentEnd = index + 1u < count
            ? tempoAt(project, index + 1u).tick : MaxTimelineTicks;
        const std::uint64_t span = segmentEnd - tempo.tick;
        const long double segmentDuration = static_cast<long double>(span) * 60.0L
            / (static_cast<long double>(tempo.bpm) * static_cast<long double>(TicksPerQuarter));
        const long double segmentEndSeconds = segmentStartSeconds + segmentDuration;
        if (targetSeconds < segmentEndSeconds || index + 1u == count) {
            const long double deltaTicks = std::max(0.0L, targetSeconds - segmentStartSeconds)
                * static_cast<long double>(tempo.bpm)
                * static_cast<long double>(TicksPerQuarter) / 60.0L;
            const long double rounded = std::floor(deltaTicks + 0.5L);
            const std::uint64_t boundedDelta = rounded > static_cast<long double>(span)
                ? span : static_cast<std::uint64_t>(rounded);
            tick = tempo.tick + boundedDelta;
            error.clear();
            return true;
        }
        segmentStartSeconds = segmentEndSeconds;
    }
    error = "audio frame could not be assigned to a tempo segment.";
    return false;
}

bool tickToPosition(const MusicalTimeline& project, std::uint64_t tick,
                    MusicalPosition& position, std::string& error) {
    if (!validate(project, error)) return false;
    if (tick > MaxTimelineTicks) {
        error = "musical tick lies beyond the supported timeline.";
        return false;
    }
    std::size_t selectedIndex = 0u;
    for (std::size_t index = 0u; index < meterCount(project); ++index) {
        if (meterAt(project, index).tick > tick) break;
        selectedIndex = index;
    }

    std::uint64_t selectedStartBar = 1u;
    for (std::size_t index = 1u; index <= selectedIndex; ++index) {
        const MeterPoint previous = meterAt(project, index - 1u);
        const MeterPoint current = meterAt(project, index);
        const std::uint64_t bars = (current.tick - previous.tick) / ticksPerBar(previous);
        if (!checkedAdd(selectedStartBar, bars, selectedStartBar)) {
            error = "musical bar position overflowed.";
            return false;
        }
    }
    const MeterPoint meter = meterAt(project, selectedIndex);
    const std::uint64_t beatTicks = ticksPerBeat(meter);
    const std::uint64_t barTicks = ticksPerBar(meter);
    const std::uint64_t offset = tick - meter.tick;
    if (!checkedAdd(selectedStartBar, offset / barTicks, position.bar)) {
        error = "musical bar position overflowed.";
        return false;
    }
    const std::uint64_t withinBar = offset % barTicks;
    position.beat = static_cast<unsigned>(withinBar / beatTicks + 1u);
    position.tickInBeat = static_cast<std::uint16_t>(withinBar % beatTicks);
    error.clear();
    return true;
}

bool positionToTick(const MusicalTimeline& project, std::uint64_t bar,
                    unsigned beat, std::uint16_t tickInBeat,
                    std::uint64_t& tick, std::string& error) {
    if (!validate(project, error)) return false;
    if (bar == 0u) {
        error = "bar numbering starts at one.";
        return false;
    }
    std::size_t selectedIndex = 0u;
    std::uint64_t selectedStartBar = 1u;
    if (!meterSegmentForBar(project, bar, selectedIndex, selectedStartBar, error)) return false;
    const MeterPoint meter = meterAt(project, selectedIndex);
    const std::uint64_t beatTicks = ticksPerBeat(meter);
    const std::uint64_t barTicks = ticksPerBar(meter);
    if (beat == 0u || beat > meter.numerator || tickInBeat >= beatTicks) {
        error = "beat or tick offset lies outside the active time signature.";
        return false;
    }
    const std::uint64_t barOffset = bar - selectedStartBar;
    if (barOffset > (MaxTimelineTicks - meter.tick) / barTicks) {
        error = "musical position lies beyond the supported timeline.";
        return false;
    }
    std::uint64_t result = meter.tick + barOffset * barTicks;
    const std::uint64_t withinBar = static_cast<std::uint64_t>(beat - 1u) * beatTicks
        + static_cast<std::uint64_t>(tickInBeat);
    if (!checkedAdd(result, withinBar, result) || result > MaxTimelineTicks) {
        error = "musical position lies beyond the supported timeline.";
        return false;
    }
    tick = result;
    error.clear();
    return true;
}

} // namespace ventu::music
