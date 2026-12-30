#include "arrangement_store.hpp"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSaveFile>
#include <QStringList>

#include <cmath>
#include <limits>
#include <type_traits>
#include <utility>

namespace ventu::arrangement {
namespace {

constexpr qint64 MaxProjectBytes = 1024 * 1024;

bool knownFieldsOnly(const QJsonObject& object, const QStringList& allowed,
                     QString& error) {
    for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
        if (!allowed.contains(it.key())) {
            error = QStringLiteral("Unsupported arrangement field: %1").arg(it.key());
            return false;
        }
    }
    return true;
}

bool readUnsigned(const QJsonObject& object, const char* key,
                  std::uint64_t& result, std::uint64_t minimum,
                  std::uint64_t maximum, QString& error) {
    const QJsonValue value = object.value(QLatin1String(key));
    if (!value.isDouble()) {
        error = QStringLiteral("Arrangement field '%1' must be an integer.")
                    .arg(QLatin1String(key));
        return false;
    }
    const double number = value.toDouble();
    if (!std::isfinite(number) || std::floor(number) != number
        || number < static_cast<double>(minimum)
        || number > static_cast<double>(maximum)) {
        error = QStringLiteral("Arrangement field '%1' is outside its allowed range.")
                    .arg(QLatin1String(key));
        return false;
    }
    result = static_cast<std::uint64_t>(number);
    return true;
}

bool readTempo(const QJsonObject& object, const char* key,
               double& result, QString& error) {
    const QJsonValue value = object.value(QLatin1String(key));
    if (!value.isDouble()) {
        error = QStringLiteral("Arrangement field '%1' must be numeric.")
                    .arg(QLatin1String(key));
        return false;
    }
    const double number = value.toDouble();
    if (!std::isfinite(number) || number < 20.0 || number > 400.0) {
        error = QStringLiteral("Arrangement field '%1' must be finite and between 20 and 400 BPM.")
                    .arg(QLatin1String(key));
        return false;
    }
    result = number;
    return true;
}

QString sectionKindName(music::SectionKind kind) {
    switch (kind) {
    case music::SectionKind::Intro: return QStringLiteral("intro");
    case music::SectionKind::Theme: return QStringLiteral("theme");
    case music::SectionKind::Build: return QStringLiteral("build");
    case music::SectionKind::Impact: return QStringLiteral("impact");
    case music::SectionKind::Break: return QStringLiteral("break");
    case music::SectionKind::Finale: return QStringLiteral("finale");
    case music::SectionKind::Outro: return QStringLiteral("outro");
    case music::SectionKind::Custom: return QStringLiteral("custom");
    }
    return {};
}

bool parseSectionKind(const QString& name, music::SectionKind& kind) {
    if (name == QStringLiteral("intro")) kind = music::SectionKind::Intro;
    else if (name == QStringLiteral("theme")) kind = music::SectionKind::Theme;
    else if (name == QStringLiteral("build")) kind = music::SectionKind::Build;
    else if (name == QStringLiteral("impact")) kind = music::SectionKind::Impact;
    else if (name == QStringLiteral("break")) kind = music::SectionKind::Break;
    else if (name == QStringLiteral("finale")) kind = music::SectionKind::Finale;
    else if (name == QStringLiteral("outro")) kind = music::SectionKind::Outro;
    else if (name == QStringLiteral("custom")) kind = music::SectionKind::Custom;
    else return false;
    return true;
}

QJsonObject tempoPointToJson(const music::TempoPoint& point) {
    return {
        {QStringLiteral("tick"), static_cast<double>(point.tick)},
        {QStringLiteral("bpm"), point.bpm}
    };
}

QJsonObject meterPointToJson(const music::MeterPoint& point) {
    return {
        {QStringLiteral("tick"), static_cast<double>(point.tick)},
        {QStringLiteral("numerator"), static_cast<int>(point.numerator)},
        {QStringLiteral("denominator"), static_cast<int>(point.denominator)}
    };
}

QJsonObject sectionToJson(const music::SectionMarker& marker) {
    return {
        {QStringLiteral("tick"), static_cast<double>(marker.tick)},
        {QStringLiteral("kind"), sectionKindName(marker.kind)},
        {QStringLiteral("label"), QString::fromUtf8(marker.label.data(),
                                                        static_cast<qsizetype>(marker.label.size()))}
    };
}

bool readTempoPoint(const QJsonValue& value, music::TempoPoint& point,
                    QString& error) {
    if (!value.isObject()) {
        error = QStringLiteral("Each tempo-map entry must be an object.");
        return false;
    }
    const QJsonObject object = value.toObject();
    if (!knownFieldsOnly(object, {QStringLiteral("tick"), QStringLiteral("bpm")}, error)) return false;
    std::uint64_t tick = 0u;
    double bpm = 0.0;
    if (!readUnsigned(object, "tick", tick, 0u, music::MaxTimelineTicks - 1u, error)
        || !readTempo(object, "bpm", bpm, error)) return false;
    point = music::TempoPoint{tick, bpm};
    return true;
}

bool readMeterPoint(const QJsonValue& value, music::MeterPoint& point,
                    QString& error) {
    if (!value.isObject()) {
        error = QStringLiteral("Each meter-map entry must be an object.");
        return false;
    }
    const QJsonObject object = value.toObject();
    if (!knownFieldsOnly(object, {
            QStringLiteral("tick"), QStringLiteral("numerator"),
            QStringLiteral("denominator")}, error)) return false;
    std::uint64_t tick = 0u;
    std::uint64_t numerator = 0u;
    std::uint64_t denominator = 0u;
    if (!readUnsigned(object, "tick", tick, 0u, music::MaxTimelineTicks - 1u, error)
        || !readUnsigned(object, "numerator", numerator, 1u, 32u, error)
        || !readUnsigned(object, "denominator", denominator, 1u, 16u, error)) return false;
    point = music::MeterPoint{
        tick, static_cast<unsigned>(numerator), static_cast<unsigned>(denominator)
    };
    return true;
}

bool readSection(const QJsonValue& value, music::SectionMarker& marker,
                 QString& error) {
    if (!value.isObject()) {
        error = QStringLiteral("Each section marker must be an object.");
        return false;
    }
    const QJsonObject object = value.toObject();
    if (!knownFieldsOnly(object, {
            QStringLiteral("tick"), QStringLiteral("kind"),
            QStringLiteral("label")}, error)) return false;
    std::uint64_t tick = 0u;
    const QJsonValue kindValue = object.value(QStringLiteral("kind"));
    const QJsonValue labelValue = object.value(QStringLiteral("label"));
    if (!readUnsigned(object, "tick", tick, 0u, music::MaxTimelineTicks - 1u, error)) return false;
    if (!kindValue.isString() || !labelValue.isString()) {
        error = QStringLiteral("Section kind and label must be strings.");
        return false;
    }
    music::SectionKind kind{};
    if (!parseSectionKind(kindValue.toString(), kind)) {
        error = QStringLiteral("Section marker has an unknown kind.");
        return false;
    }
    const QByteArray label = labelValue.toString().toUtf8();
    marker = music::SectionMarker{tick, kind, label.toStdString()};
    return true;
}

bool validateFilePath(const QString& path, QFileInfo& info, QString& error) {
    if (path.trimmed().isEmpty()) {
        error = QStringLiteral("Arrangement file path is empty.");
        return false;
    }
    info.setFile(path);
    if (info.isSymLink() || (info.exists() && !info.isFile())) {
        error = QStringLiteral("Arrangement path must be a regular file, not a symbolic link or special path.");
        return false;
    }
    return true;
}

} // namespace

QJsonObject toJson(const music::MusicalTimeline& timeline, QString& error) {
    error.clear();
    std::string validationError;
    if (!music::validate(timeline, validationError)) {
        error = QString::fromUtf8(validationError.c_str());
        return {};
    }

    QJsonArray tempoMap;
    for (const music::TempoPoint& point : timeline.tempoMap) {
        tempoMap.append(tempoPointToJson(point));
    }

    QJsonArray meterMap;
    for (const music::MeterPoint& point : timeline.meterMap) {
        meterMap.append(meterPointToJson(point));
    }

    QJsonArray sections;
    for (const music::SectionMarker& marker : timeline.sections) {
        sections.append(sectionToJson(marker));
    }

    return {
        {QStringLiteral("schema"), QString::fromLatin1(SchemaId)},
        {QStringLiteral("version"), SchemaVersion},
        {QStringLiteral("sample_rate_hz"), static_cast<int>(timeline.sampleRate)},
        {QStringLiteral("fallback_tempo_bpm"), timeline.fallbackTempo},
        {QStringLiteral("fallback_meter"), QJsonObject{
            {QStringLiteral("numerator"), static_cast<int>(timeline.fallbackNumerator)},
            {QStringLiteral("denominator"), static_cast<int>(timeline.fallbackDenominator)}
        }},
        {QStringLiteral("tempo_map"), tempoMap},
        {QStringLiteral("meter_map"), meterMap},
        {QStringLiteral("sections"), sections}
    };
}

bool fromJson(const QJsonObject& document, music::MusicalTimeline& restored,
              QString& error) {
    error.clear();
    const QStringList fields{
        QStringLiteral("schema"), QStringLiteral("version"),
        QStringLiteral("sample_rate_hz"), QStringLiteral("fallback_tempo_bpm"),
        QStringLiteral("fallback_meter"), QStringLiteral("tempo_map"),
        QStringLiteral("meter_map"), QStringLiteral("sections")
    };
    if (!knownFieldsOnly(document, fields, error)) return false;
    if (document.value(QStringLiteral("schema")).toString() != QLatin1String(SchemaId)) {
        error = QStringLiteral("Unsupported arrangement schema. Expected %1.")
                    .arg(QString::fromLatin1(SchemaId));
        return false;
    }
    std::uint64_t version = 0u;
    std::uint64_t sampleRate = 0u;
    if (!readUnsigned(document, "version", version, SchemaVersion, SchemaVersion, error)
        || !readUnsigned(document, "sample_rate_hz", sampleRate, 8000u, 192000u, error)) {
        return false;
    }

    music::MusicalTimeline candidate;
    candidate.sampleRate = static_cast<unsigned>(sampleRate);
    if (!readTempo(document, "fallback_tempo_bpm", candidate.fallbackTempo, error)) return false;

    const QJsonValue fallbackValue = document.value(QStringLiteral("fallback_meter"));
    if (!fallbackValue.isObject()) {
        error = QStringLiteral("Fallback meter must be an object.");
        return false;
    }
    const QJsonObject fallback = fallbackValue.toObject();
    if (!knownFieldsOnly(fallback, {
            QStringLiteral("numerator"), QStringLiteral("denominator")}, error)) return false;
    std::uint64_t numerator = 0u;
    std::uint64_t denominator = 0u;
    if (!readUnsigned(fallback, "numerator", numerator, 1u, 32u, error)
        || !readUnsigned(fallback, "denominator", denominator, 1u, 16u, error)) return false;
    candidate.fallbackNumerator = static_cast<unsigned>(numerator);
    candidate.fallbackDenominator = static_cast<unsigned>(denominator);

    const auto readArray = [&error](const QJsonValue& value, const char* name,
                                    std::size_t maximum, auto&& reader, auto& output) {
        if (!value.isArray()) {
            error = QStringLiteral("Arrangement field '%1' must be an array.")
                        .arg(QString::fromLatin1(name));
            return false;
        }
        const QJsonArray array = value.toArray();
        if (static_cast<std::size_t>(array.size()) > maximum) {
            error = QStringLiteral("Arrangement field '%1' exceeds its entry limit.")
                        .arg(QString::fromLatin1(name));
            return false;
        }
        output.reserve(static_cast<std::size_t>(array.size()));
        for (const QJsonValue& item : array) {
            typename std::decay_t<decltype(output)>::value_type parsed{};
            if (!reader(item, parsed, error)) return false;
            output.push_back(std::move(parsed));
        }
        return true;
    };

    if (!readArray(document.value(QStringLiteral("tempo_map")), "tempo_map",
                   music::MaxTempoChanges, readTempoPoint, candidate.tempoMap)
        || !readArray(document.value(QStringLiteral("meter_map")), "meter_map",
                      music::MaxMeterChanges, readMeterPoint, candidate.meterMap)
        || !readArray(document.value(QStringLiteral("sections")), "sections",
                      music::MaxSectionMarkers, readSection, candidate.sections)) {
        return false;
    }

    std::string validationError;
    if (!music::validate(candidate, validationError)) {
        error = QString::fromUtf8(validationError.c_str());
        return false;
    }
    restored = std::move(candidate);
    return true;
}

bool saveToFile(const QString& path, const music::MusicalTimeline& timeline,
                QString& error) {
    error.clear();
    QFileInfo info;
    if (!validateFilePath(path, info, error)) return false;

    const QJsonObject object = toJson(timeline, error);
    if (!error.isEmpty()) return false;
    const QByteArray bytes = QJsonDocument(object).toJson(QJsonDocument::Indented);
    if (bytes.size() > MaxProjectBytes) {
        error = QStringLiteral("Arrangement project exceeds the 1 MiB file limit.");
        return false;
    }
    if (!QDir().mkpath(info.absolutePath())) {
        error = QStringLiteral("Cannot create the arrangement project directory.");
        return false;
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        error = file.errorString();
        return false;
    }
    if (file.write(bytes) != bytes.size()) {
        error = file.errorString();
        file.cancelWriting();
        return false;
    }
    if (!file.commit()) {
        error = file.errorString();
        return false;
    }
    return true;
}

bool loadFromFile(const QString& path, music::MusicalTimeline& restored,
                  QString& error) {
    error.clear();
    QFileInfo info;
    if (!validateFilePath(path, info, error)) return false;
    if (!info.exists() || !info.isFile()) {
        error = QStringLiteral("Arrangement source must be an existing regular file.");
        return false;
    }
    if (info.size() > MaxProjectBytes) {
        error = QStringLiteral("Arrangement project exceeds the 1 MiB file limit.");
        return false;
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = file.errorString();
        return false;
    }
    const QByteArray bytes = file.read(MaxProjectBytes + 1);
    if (bytes.size() > MaxProjectBytes || file.error() != QFileDevice::NoError) {
        error = QStringLiteral("Could not read the arrangement project within the file limit.");
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(bytes, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        error = QStringLiteral("Invalid arrangement JSON: %1").arg(parseError.errorString());
        return false;
    }
    return fromJson(document.object(), restored, error);
}

} // namespace ventu::arrangement
