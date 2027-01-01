#include "arrangement_store.hpp"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonObject>
#include <QTemporaryDir>

#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ventu::music::MusicalTimeline fixture() {
    ventu::music::MusicalTimeline timeline;
    timeline.sampleRate = 48000u;
    timeline.fallbackTempo = 93.0;
    timeline.fallbackNumerator = 4u;
    timeline.fallbackDenominator = 4u;
    timeline.tempoMap = {
        {0u, 93.0},
        {ventu::music::TicksPerQuarter * 16u, 140.0},
        {ventu::music::TicksPerQuarter * 32u, 76.5}
    };
    timeline.meterMap = {
        {0u, 4u, 4u},
        {ventu::music::TicksPerQuarter * 16u, 3u, 4u},
        {ventu::music::TicksPerQuarter * 28u, 6u, 8u}
    };
    timeline.sections = {
        {0u, ventu::music::SectionKind::Intro, "Intro"},
        {ventu::music::TicksPerQuarter * 16u, ventu::music::SectionKind::Build, "Rising theme"},
        {ventu::music::TicksPerQuarter * 28u, ventu::music::SectionKind::Impact, "Main impact"},
        {ventu::music::TicksPerQuarter * 40u, ventu::music::SectionKind::Outro, "Outro"}
    };
    return timeline;
}
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QString error;
    const auto original = fixture();

    const QJsonObject json = ventu::arrangement::toJson(original, error);
    require(error.isEmpty() && !json.isEmpty(), "valid musical timeline should serialize");
    require(json.value("schema").toString()
                == QLatin1String(ventu::arrangement::SchemaId),
            "schema identity should be stable");

    ventu::music::MusicalTimeline restored;
    require(ventu::arrangement::fromJson(json, restored, error),
            "serialized timebase should parse");
    require(restored.sampleRate == original.sampleRate
            && restored.fallbackTempo == original.fallbackTempo
            && restored.fallbackNumerator == original.fallbackNumerator
            && restored.fallbackDenominator == original.fallbackDenominator,
            "fallback timing should round trip");
    require(restored.tempoMap.size() == original.tempoMap.size()
            && restored.tempoMap[1].tick == original.tempoMap[1].tick
            && restored.tempoMap[1].bpm == original.tempoMap[1].bpm,
            "tempo changes should round trip");
    require(restored.meterMap.size() == original.meterMap.size()
            && restored.meterMap[2].numerator == 6u
            && restored.meterMap[2].denominator == 8u,
            "meter changes should round trip");
    require(restored.sections.size() == original.sections.size()
            && restored.sections[2].kind == ventu::music::SectionKind::Impact
            && restored.sections[2].label == "Main impact",
            "named section markers should round trip");

    auto unknownSchema = json;
    unknownSchema.insert("schema", "ventusample.arrangement-timebase.v99");
    auto unchanged = fixture();
    const auto beforeFailure = unchanged.tempoMap;
    require(!ventu::arrangement::fromJson(unknownSchema, unchanged, error),
            "unknown schema version must be rejected");
    require(unchanged.tempoMap.size() == beforeFailure.size()
            && unchanged.tempoMap[1].bpm == beforeFailure[1].bpm,
            "failed parsing must not modify the destination timeline");

    auto unknownField = json;
    unknownField.insert("tracks", QJsonArray{});
    require(!ventu::arrangement::fromJson(unknownField, unchanged, error),
            "unknown top-level fields must be rejected");

    auto malformedTempo = json;
    auto tempoMap = malformedTempo.value("tempo_map").toArray();
    auto tempoPoint = tempoMap.at(1).toObject();
    tempoPoint.insert("bpm", 999.0);
    tempoMap.replace(1, tempoPoint);
    malformedTempo.insert("tempo_map", tempoMap);
    require(!ventu::arrangement::fromJson(malformedTempo, unchanged, error),
            "out-of-range tempo values must be rejected");

    auto outOfRangeTick = json;
    auto outOfRangeTempoMap = outOfRangeTick.value("tempo_map").toArray();
    auto outOfRangeTempoPoint = outOfRangeTempoMap.at(1).toObject();
    outOfRangeTempoPoint.insert(
        "tick", static_cast<double>(ventu::music::MaxTimelineTicks));
    outOfRangeTempoMap.replace(1, outOfRangeTempoPoint);
    outOfRangeTick.insert("tempo_map", outOfRangeTempoMap);
    const auto beforeOutOfRangeFailure = unchanged.tempoMap;
    require(!ventu::arrangement::fromJson(outOfRangeTick, unchanged, error),
            "tempo points at or beyond the timeline limit must be rejected");
    require(unchanged.tempoMap.size() == beforeOutOfRangeFailure.size()
            && unchanged.tempoMap[1].tick == beforeOutOfRangeFailure[1].tick,
            "out-of-range parsing must leave the destination timeline unchanged");

    auto malformedMeter = json;
    auto meterMap = malformedMeter.value("meter_map").toArray();
    auto meterPoint = meterMap.at(1).toObject();
    meterPoint.insert("tick", 1);
    meterMap.replace(1, meterPoint);
    malformedMeter.insert("meter_map", meterMap);
    require(!ventu::arrangement::fromJson(malformedMeter, unchanged, error),
            "meter changes off a bar boundary must be rejected");

    auto malformedSection = json;
    auto sections = malformedSection.value("sections").toArray();
    auto section = sections.at(0).toObject();
    section.insert("kind", "not-a-section");
    sections.replace(0, section);
    malformedSection.insert("sections", sections);
    require(!ventu::arrangement::fromJson(malformedSection, unchanged, error),
            "unknown section categories must be rejected");

    QTemporaryDir directory;
    require(directory.isValid(), "temporary directory should be available");
    const QString path = directory.filePath("cinematic-arrangement.ventu.json");
    require(ventu::arrangement::saveToFile(path, original, error),
            "arrangement should save atomically");
    ventu::music::MusicalTimeline loaded;
    require(ventu::arrangement::loadFromFile(path, loaded, error),
            "saved arrangement should reload");
    require(loaded.sections.size() == original.sections.size()
            && loaded.sections.back().label == "Outro"
            && loaded.tempoMap.back().bpm == 76.5,
            "file save/load should preserve the full timebase");

    const QString oversizedPath = directory.filePath("oversized.ventu.json");
    QFile oversized(oversizedPath);
    require(oversized.open(QIODevice::WriteOnly), "oversized fixture should open");
    const QByteArray oversizedBytes(1024 * 1024 + 1, ' ');
    require(oversized.write(oversizedBytes) == oversizedBytes.size(),
            "oversized fixture should be written");
    oversized.close();
    require(!ventu::arrangement::loadFromFile(oversizedPath, loaded, error),
            "oversized arrangement must be rejected");

    std::cout << "VentuSample arrangement store tests passed.\n";
    return EXIT_SUCCESS;
}
