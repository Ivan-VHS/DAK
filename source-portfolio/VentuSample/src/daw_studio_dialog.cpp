#include "daw_studio_dialog.hpp"

#ifdef VENTU_HAS_QT_MULTIMEDIA
#include "audio_player_dialog.hpp"
#endif

#include "audio_suite.hpp"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QItemSelectionModel>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QLineEdit>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QSplitter>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <limits>
#include <string>
#include <utility>

namespace ventu {
namespace {

constexpr int kRulerHeight = 30;
constexpr int kTrackHeight = 72;
constexpr int kTrackLabelWidth = 152;
constexpr int kBarWidth = 108;
constexpr int kSnapTicks = static_cast<int>(music::TicksPerQuarter / 4u);

std::string utf8(const QString& value) {
    const QByteArray bytes = value.toUtf8();
    return std::string(bytes.constData(), static_cast<std::size_t>(bytes.size()));
}

QString fromUtf8(const std::string& value) {
    return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}

std::filesystem::path pathFromQString(const QString& value) {
#ifdef _WIN32
    return std::filesystem::path(value.toStdWString());
#else
    const QByteArray bytes = value.toUtf8();
    return std::filesystem::u8path(
        std::string(bytes.constData(), static_cast<std::size_t>(bytes.size())));
#endif
}

QString pathToQString(const std::filesystem::path& value) {
#ifdef _WIN32
    return QString::fromStdWString(value.wstring());
#else
    const auto bytes = value.u8string();
    return QString::fromUtf8(reinterpret_cast<const char*>(bytes.data()),
                             static_cast<qsizetype>(bytes.size()));
#endif
}

bool readUnsigned(const QJsonObject& object, const char* key, std::uint64_t& output) {
    const QJsonValue value = object.value(QLatin1String(key));
    if (!value.isDouble()) return false;
    const double number = value.toDouble();
    if (!std::isfinite(number) || number < 0.0 || std::floor(number) != number
        || number >= std::ldexp(1.0, 64)) {
        return false;
    }
    output = static_cast<std::uint64_t>(number);
    return true;
}

bool readNumber(const QJsonObject& object, const char* key, double& output) {
    const QJsonValue value = object.value(QLatin1String(key));
    if (!value.isDouble()) return false;
    output = value.toDouble();
    return std::isfinite(output);
}

bool readBool(const QJsonObject& object, const char* key, bool& output) {
    const QJsonValue value = object.value(QLatin1String(key));
    if (!value.isBool()) return false;
    output = value.toBool();
    return true;
}

QJsonObject effectToJson(const AudioPluginChainItem& item) {
    QJsonObject object;
    object.insert("plugin", fromUtf8(item.pluginId));
    object.insert("amount", item.parameters.amount);
    object.insert("wet", item.parameters.wet);
    object.insert("rate", item.parameters.rate);
    object.insert("tone", item.parameters.tone);
    object.insert("width", item.parameters.width);
    return object;
}

bool effectFromJson(const QJsonValue& value, AudioPluginChainItem& item) {
    if (!value.isObject()) return false;
    const QJsonObject object = value.toObject();
    if (!object.value("plugin").isString()) return false;
    item.pluginId = utf8(object.value("plugin").toString());
    double amount = 0.0;
    double wet = 0.0;
    double rate = 0.0;
    double tone = 0.0;
    double width = 0.0;
    if (!readNumber(object, "amount", amount) || !readNumber(object, "wet", wet)
        || !readNumber(object, "rate", rate) || !readNumber(object, "tone", tone)
        || !readNumber(object, "width", width)) {
        return false;
    }
    item.parameters.amount = static_cast<float>(amount);
    item.parameters.wet = static_cast<float>(wet);
    item.parameters.rate = static_cast<float>(rate);
    item.parameters.tone = static_cast<float>(tone);
    item.parameters.width = static_cast<float>(width);
    return true;
}

QJsonArray effectsToJson(const std::vector<AudioPluginChainItem>& effects) {
    QJsonArray result;
    for (const auto& effect : effects) result.append(effectToJson(effect));
    return result;
}

bool effectsFromJson(const QJsonValue& value, std::vector<AudioPluginChainItem>& effects) {
    if (!value.isArray()) return false;
    const QJsonArray array = value.toArray();
    if (array.size() > static_cast<qsizetype>(daw::MaxEffectChainItems)) return false;
    for (const auto& itemValue : array) {
        AudioPluginChainItem item;
        if (!effectFromJson(itemValue, item)) return false;
        effects.push_back(std::move(item));
    }
    return true;
}

QJsonObject projectToJson(const daw::Project& project) {
    QJsonObject root;
    root.insert("schema", "ventusample.daw-project.v1");
    root.insert("version", 1);
    root.insert("name", fromUtf8(project.name));
    root.insert("sampleRate", static_cast<int>(project.timeline.sampleRate));
    root.insert("fallbackTempo", project.timeline.fallbackTempo);
    root.insert("fallbackNumerator", static_cast<int>(project.timeline.fallbackNumerator));
    root.insert("fallbackDenominator", static_cast<int>(project.timeline.fallbackDenominator));

    QJsonArray tempos;
    for (const auto& point : project.timeline.tempoMap) {
        QJsonObject item;
        item.insert("tick", static_cast<double>(point.tick));
        item.insert("bpm", point.bpm);
        tempos.append(item);
    }
    root.insert("tempoMap", tempos);

    QJsonArray meters;
    for (const auto& point : project.timeline.meterMap) {
        QJsonObject item;
        item.insert("tick", static_cast<double>(point.tick));
        item.insert("numerator", static_cast<int>(point.numerator));
        item.insert("denominator", static_cast<int>(point.denominator));
        meters.append(item);
    }
    root.insert("meterMap", meters);

    QJsonArray sections;
    for (const auto& marker : project.timeline.sections) {
        QJsonObject item;
        item.insert("tick", static_cast<double>(marker.tick));
        item.insert("kind", static_cast<int>(marker.kind));
        item.insert("label", fromUtf8(marker.label));
        sections.append(item);
    }
    root.insert("sections", sections);

    QJsonArray tracks;
    for (const auto& track : project.tracks) {
        QJsonObject item;
        item.insert("id", fromUtf8(track.id));
        item.insert("name", fromUtf8(track.name));
        item.insert("kind", track.kind == daw::TrackKind::Audio ? "audio" : "midi");
        item.insert("muted", track.muted);
        item.insert("solo", track.solo);
        item.insert("gainDb", track.gainDb);
        item.insert("pan", track.pan);
        item.insert("inserts", effectsToJson(track.inserts));

        QJsonArray audioClips;
        for (const auto& clip : track.audioClips) {
            QJsonObject entry;
            entry.insert("id", fromUtf8(clip.id));
            entry.insert("name", fromUtf8(clip.name));
            entry.insert("source", pathToQString(clip.sourcePath));
            entry.insert("startTick", static_cast<double>(clip.startTick));
            entry.insert("displayLengthTicks", static_cast<double>(clip.displayLengthTicks));
            entry.insert("sourceOffsetFrames", static_cast<double>(clip.sourceOffsetFrames));
            entry.insert("sourceLengthFrames", static_cast<double>(clip.sourceLengthFrames));
            entry.insert("sourceSampleRate", static_cast<int>(clip.sourceSampleRate));
            entry.insert("fadeInFrames", static_cast<double>(clip.fadeInFrames));
            entry.insert("fadeOutFrames", static_cast<double>(clip.fadeOutFrames));
            entry.insert("gainDb", clip.gainDb);
            audioClips.append(entry);
        }
        item.insert("audioClips", audioClips);

        QJsonArray midiClips;
        for (const auto& clip : track.midiClips) {
            QJsonObject entry;
            entry.insert("id", fromUtf8(clip.id));
            entry.insert("name", fromUtf8(clip.name));
            entry.insert("startTick", static_cast<double>(clip.startTick));
            entry.insert("lengthTicks", static_cast<double>(clip.lengthTicks));
            QJsonArray notes;
            for (const auto& note : clip.notes) {
                QJsonObject noteItem;
                noteItem.insert("startTick", static_cast<double>(note.startTick));
                noteItem.insert("durationTicks", static_cast<double>(note.durationTicks));
                noteItem.insert("pitch", static_cast<int>(note.pitch));
                noteItem.insert("velocity", static_cast<int>(note.velocity));
                noteItem.insert("channel", static_cast<int>(note.channel));
                notes.append(noteItem);
            }
            entry.insert("notes", notes);
            midiClips.append(entry);
        }
        item.insert("midiClips", midiClips);

        QJsonArray automation;
        for (const auto& point : track.gainAutomation) {
            QJsonObject entry;
            entry.insert("tick", static_cast<double>(point.tick));
            entry.insert("gainDb", point.gainDb);
            automation.append(entry);
        }
        item.insert("gainAutomation", automation);
        tracks.append(item);
    }
    root.insert("tracks", tracks);
    root.insert("masterInserts", effectsToJson(project.masterInserts));
    return root;
}

bool projectFromJson(const QJsonObject& root, daw::Project& project, QString& errorText) {
    if (root.value("schema").toString() != QStringLiteral("ventusample.daw-project.v1")
        || root.value("version").toInt(-1) != 1) {
        errorText = "Формат проекта не поддерживается. Ожидается ventusample.daw-project.v1.";
        return false;
    }
    if (!root.value("name").isString() || !root.value("tracks").isArray()) {
        errorText = "В проекте отсутствуют обязательные поля name или tracks.";
        return false;
    }

    daw::Project candidate;
    candidate.name = utf8(root.value("name").toString());
    std::uint64_t sampleRate = 0u;
    if (!readUnsigned(root, "sampleRate", sampleRate) || sampleRate > 192000u
        || !readNumber(root, "fallbackTempo", candidate.timeline.fallbackTempo)) {
        errorText = "Частота дискретизации или темп проекта повреждены.";
        return false;
    }
    candidate.timeline.sampleRate = static_cast<unsigned>(sampleRate);
    std::uint64_t numerator = 0u;
    std::uint64_t denominator = 0u;
    if (!readUnsigned(root, "fallbackNumerator", numerator)
        || !readUnsigned(root, "fallbackDenominator", denominator)
        || numerator > 32u || denominator > 32u) {
        errorText = "Размер такта проекта повреждён.";
        return false;
    }
    candidate.timeline.fallbackNumerator = static_cast<unsigned>(numerator);
    candidate.timeline.fallbackDenominator = static_cast<unsigned>(denominator);

    const QJsonValue tempoValue = root.value("tempoMap");
    if (!tempoValue.isArray()
        || tempoValue.toArray().size() > static_cast<qsizetype>(music::MaxTempoChanges)) {
        errorText = "tempoMap должен быть массивом в пределах лимита точек темпа.";
        return false;
    }
    for (const auto& value : tempoValue.toArray()) {
        if (!value.isObject()) {
            errorText = "Обнаружена повреждённая точка темпа.";
            return false;
        }
        const QJsonObject object = value.toObject();
        music::TempoPoint point;
        if (!readUnsigned(object, "tick", point.tick)
            || !readNumber(object, "bpm", point.bpm)) {
            errorText = "Обнаружена повреждённая точка темпа.";
            return false;
        }
        candidate.timeline.tempoMap.push_back(point);
    }

    const QJsonValue meterValue = root.value("meterMap");
    if (!meterValue.isArray()
        || meterValue.toArray().size() > static_cast<qsizetype>(music::MaxMeterChanges)) {
        errorText = "meterMap должен быть массивом в пределах лимита точек размера.";
        return false;
    }
    for (const auto& value : meterValue.toArray()) {
        if (!value.isObject()) {
            errorText = "Обнаружена повреждённая точка размера.";
            return false;
        }
        const QJsonObject object = value.toObject();
        std::uint64_t tick = 0u;
        std::uint64_t meterNumerator = 0u;
        std::uint64_t meterDenominator = 0u;
        if (!readUnsigned(object, "tick", tick)
            || !readUnsigned(object, "numerator", meterNumerator)
            || !readUnsigned(object, "denominator", meterDenominator)
            || meterNumerator > 32u || meterDenominator > 32u) {
            errorText = "Обнаружена повреждённая точка размера.";
            return false;
        }
        candidate.timeline.meterMap.push_back({
            tick, static_cast<unsigned>(meterNumerator), static_cast<unsigned>(meterDenominator)
        });
    }

    const QJsonValue sectionValue = root.value("sections");
    if (!sectionValue.isArray()
        || sectionValue.toArray().size() > static_cast<qsizetype>(music::MaxSectionMarkers)) {
        errorText = "sections должен быть массивом в пределах лимита маркеров.";
        return false;
    }
    for (const auto& value : sectionValue.toArray()) {
        if (!value.isObject()) {
            errorText = "Обнаружен повреждённый маркер секции.";
            return false;
        }
        const QJsonObject object = value.toObject();
        std::uint64_t tick = 0u;
        std::uint64_t kind = 0u;
        if (!readUnsigned(object, "tick", tick) || !readUnsigned(object, "kind", kind)
            || kind > static_cast<std::uint64_t>(music::SectionKind::Custom)
            || !object.value("label").isString()) {
            errorText = "Обнаружен повреждённый маркер секции.";
            return false;
        }
        candidate.timeline.sections.push_back({
            tick, static_cast<music::SectionKind>(kind), utf8(object.value("label").toString())
        });
    }

    const QJsonArray tracks = root.value("tracks").toArray();
    if (tracks.size() > static_cast<qsizetype>(daw::MaxTracks)) {
        errorText = "Проект превышает лимит дорожек.";
        return false;
    }
    std::size_t totalAudioClips = 0u;
    std::size_t totalMidiClips = 0u;
    std::size_t totalMidiNotes = 0u;
    std::size_t totalAutomationPoints = 0u;
    for (const auto& trackValue : tracks) {
        if (!trackValue.isObject()) {
            errorText = "Обнаружена повреждённая дорожка.";
            return false;
        }
        const QJsonObject object = trackValue.toObject();
        if (!object.value("id").isString() || !object.value("name").isString()
            || !object.value("kind").isString()) {
            errorText = "У дорожки отсутствуют обязательные поля.";
            return false;
        }
        daw::Track track;
        track.id = utf8(object.value("id").toString());
        track.name = utf8(object.value("name").toString());
        const QString kind = object.value("kind").toString();
        if (kind == QStringLiteral("audio")) track.kind = daw::TrackKind::Audio;
        else if (kind == QStringLiteral("midi")) track.kind = daw::TrackKind::Midi;
        else {
            errorText = "Тип дорожки не поддерживается.";
            return false;
        }
        if (!readBool(object, "muted", track.muted) || !readBool(object, "solo", track.solo)
            || !readNumber(object, "gainDb", track.gainDb)
            || !readNumber(object, "pan", track.pan)
            || !effectsFromJson(object.value("inserts"), track.inserts)) {
            errorText = "Настройки микшера или цепочка эффектов повреждены.";
            return false;
        }

        const QJsonValue audioValue = object.value("audioClips");
        const QJsonValue midiValue = object.value("midiClips");
        const QJsonValue automationValue = object.value("gainAutomation");
        if (!audioValue.isArray() || !midiValue.isArray() || !automationValue.isArray()) {
            errorText = "Коллекции клипов или автоматизации должны быть массивами.";
            return false;
        }
        totalAudioClips += static_cast<std::size_t>(audioValue.toArray().size());
        totalMidiClips += static_cast<std::size_t>(midiValue.toArray().size());
        totalAutomationPoints += static_cast<std::size_t>(automationValue.toArray().size());
        if (totalAudioClips > daw::MaxAudioClips || totalMidiClips > daw::MaxMidiClips
            || totalAutomationPoints > daw::MaxAutomationPoints) {
            errorText = "Проект превышает лимит аудиоклипов, MIDI-клипов или точек автоматизации.";
            return false;
        }
        for (const auto& clipValue : audioValue.toArray()) {
            if (!clipValue.isObject()) {
                errorText = "Обнаружен повреждённый аудиоклип.";
                return false;
            }
            const QJsonObject clipObject = clipValue.toObject();
            if (!clipObject.value("id").isString() || !clipObject.value("name").isString()
                || !clipObject.value("source").isString()) {
                errorText = "У аудиоклипа отсутствуют обязательные поля.";
                return false;
            }
            daw::AudioClip clip;
            clip.id = utf8(clipObject.value("id").toString());
            clip.name = utf8(clipObject.value("name").toString());
            clip.sourcePath = pathFromQString(clipObject.value("source").toString());
            std::uint64_t sourceRate = 0u;
            if (!readUnsigned(clipObject, "startTick", clip.startTick)
                || !readUnsigned(clipObject, "displayLengthTicks", clip.displayLengthTicks)
                || !readUnsigned(clipObject, "sourceOffsetFrames", clip.sourceOffsetFrames)
                || !readUnsigned(clipObject, "sourceLengthFrames", clip.sourceLengthFrames)
                || !readUnsigned(clipObject, "sourceSampleRate", sourceRate)
                || !readUnsigned(clipObject, "fadeInFrames", clip.fadeInFrames)
                || !readUnsigned(clipObject, "fadeOutFrames", clip.fadeOutFrames)
                || !readNumber(clipObject, "gainDb", clip.gainDb)
                || sourceRate > 192000u) {
                errorText = "Параметры аудиоклипа повреждены.";
                return false;
            }
            clip.sourceSampleRate = static_cast<std::uint32_t>(sourceRate);
            track.audioClips.push_back(std::move(clip));
        }

        for (const auto& clipValue : midiValue.toArray()) {
            if (!clipValue.isObject()) {
                errorText = "Обнаружен повреждённый MIDI-клип.";
                return false;
            }
            const QJsonObject clipObject = clipValue.toObject();
            if (!clipObject.value("id").isString() || !clipObject.value("name").isString()
                || !clipObject.value("notes").isArray()) {
                errorText = "У MIDI-клипа отсутствуют обязательные поля.";
                return false;
            }
            daw::MidiClip clip;
            clip.id = utf8(clipObject.value("id").toString());
            clip.name = utf8(clipObject.value("name").toString());
            if (!readUnsigned(clipObject, "startTick", clip.startTick)
                || !readUnsigned(clipObject, "lengthTicks", clip.lengthTicks)) {
                errorText = "Положение или длина MIDI-клипа повреждены.";
                return false;
            }
            const QJsonArray notes = clipObject.value("notes").toArray();
            totalMidiNotes += static_cast<std::size_t>(notes.size());
            if (notes.size() > static_cast<qsizetype>(daw::MaxMidiNotes)
                || totalMidiNotes > daw::MaxMidiNotes) {
                errorText = "MIDI-клип превышает лимит нот.";
                return false;
            }
            for (const auto& noteValue : notes) {
                if (!noteValue.isObject()) {
                    errorText = "Обнаружена повреждённая MIDI-нота.";
                    return false;
                }
                const QJsonObject noteObject = noteValue.toObject();
                std::uint64_t pitch = 0u;
                std::uint64_t velocity = 0u;
                std::uint64_t channel = 0u;
                daw::MidiNote note;
                if (!readUnsigned(noteObject, "startTick", note.startTick)
                    || !readUnsigned(noteObject, "durationTicks", note.durationTicks)
                    || !readUnsigned(noteObject, "pitch", pitch)
                    || !readUnsigned(noteObject, "velocity", velocity)
                    || !readUnsigned(noteObject, "channel", channel)
                    || pitch > 255u || velocity > 255u || channel > 255u) {
                    errorText = "Параметры MIDI-ноты повреждены.";
                    return false;
                }
                note.pitch = static_cast<std::uint8_t>(pitch);
                note.velocity = static_cast<std::uint8_t>(velocity);
                note.channel = static_cast<std::uint8_t>(channel);
                clip.notes.push_back(note);
            }
            track.midiClips.push_back(std::move(clip));
        }

        for (const auto& pointValue : automationValue.toArray()) {
            if (!pointValue.isObject()) {
                errorText = "Обнаружена повреждённая точка автоматизации.";
                return false;
            }
            const QJsonObject pointObject = pointValue.toObject();
            daw::AutomationPoint point;
            if (!readUnsigned(pointObject, "tick", point.tick)
                || !readNumber(pointObject, "gainDb", point.gainDb)) {
                errorText = "Параметры автоматизации повреждены.";
                return false;
            }
            track.gainAutomation.push_back(point);
        }
        candidate.tracks.push_back(std::move(track));
    }

    if (!effectsFromJson(root.value("masterInserts"), candidate.masterInserts)) {
        errorText = "Цепочка мастер-эффектов повреждена.";
        return false;
    }
    std::string validationError;
    if (!daw::validate(candidate, validationError)) {
        errorText = fromUtf8(validationError);
        return false;
    }
    project = std::move(candidate);
    errorText.clear();
    return true;
}

void setCell(QTableWidget* table, int row, int column, const QString& value) {
    auto* item = new QTableWidgetItem(value);
    item->setTextAlignment(Qt::AlignCenter);
    table->setItem(row, column, item);
}

QPushButton* makeButton(const QString& label, QWidget* parent) {
    auto* button = new QPushButton(label, parent);
    button->setMinimumHeight(34);
    return button;
}

} // namespace

DawTimelineWidget::DawTimelineWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setMinimumSize(900, 300);
    setAccessibleName("Ventu DAW arrangement timeline");
    setAccessibleDescription("Multitrack arrangement. Drag clips horizontally to move them on a sixteenth-note grid.");
}

void DawTimelineWidget::setProject(daw::Project* project) {
    project_ = project;
    updateGeometry();
    update();
}

void DawTimelineWidget::setSelection(int trackIndex, int clipKind, int clipIndex) {
    selectedTrackIndex_ = trackIndex;
    selectedClipKind_ = clipKind;
    selectedClipIndex_ = clipIndex;
    update();
}

QSize DawTimelineWidget::sizeHint() const {
    std::uint64_t endTick = daw::TicksPerBar * 16u;
    if (project_ != nullptr) {
        for (const auto& track : project_->tracks) {
            for (const auto& clip : track.audioClips)
                endTick = std::max(endTick, clip.startTick + clip.displayLengthTicks);
            for (const auto& clip : track.midiClips)
                endTick = std::max(endTick, clip.startTick + clip.lengthTicks);
        }
    }
    const auto bars = std::clamp<std::uint64_t>(
        (endTick + daw::TicksPerBar - 1u) / daw::TicksPerBar, 16u, 128u);
    const int width = kTrackLabelWidth + static_cast<int>(bars) * kBarWidth + 24;
    const int trackCount = project_ == nullptr ? 1 : static_cast<int>(project_->tracks.size());
    const int height = kRulerHeight + std::max(1, trackCount) * kTrackHeight + 8;
    return QSize(width, height);
}

std::uint64_t DawTimelineWidget::clipLengthTicks(int trackIndex, int clipKind,
                                                  int clipIndex) const {
    if (project_ == nullptr || trackIndex < 0
        || trackIndex >= static_cast<int>(project_->tracks.size())) return 0u;
    const auto& track = project_->tracks[static_cast<std::size_t>(trackIndex)];
    if (clipKind == 0 && clipIndex >= 0
        && clipIndex < static_cast<int>(track.audioClips.size())) {
        return track.audioClips[static_cast<std::size_t>(clipIndex)].displayLengthTicks;
    }
    if (clipKind == 1 && clipIndex >= 0
        && clipIndex < static_cast<int>(track.midiClips.size())) {
        return track.midiClips[static_cast<std::size_t>(clipIndex)].lengthTicks;
    }
    return 0u;
}

std::uint64_t DawTimelineWidget::clipStartTick(int trackIndex, int clipKind,
                                                int clipIndex) const {
    if (project_ == nullptr || trackIndex < 0
        || trackIndex >= static_cast<int>(project_->tracks.size())) return 0u;
    const auto& track = project_->tracks[static_cast<std::size_t>(trackIndex)];
    if (clipKind == 0 && clipIndex >= 0
        && clipIndex < static_cast<int>(track.audioClips.size())) {
        return track.audioClips[static_cast<std::size_t>(clipIndex)].startTick;
    }
    if (clipKind == 1 && clipIndex >= 0
        && clipIndex < static_cast<int>(track.midiClips.size())) {
        return track.midiClips[static_cast<std::size_t>(clipIndex)].startTick;
    }
    return 0u;
}

QRect DawTimelineWidget::clipRectangle(int trackIndex, int clipKind, int clipIndex) const {
    const std::uint64_t start = clipStartTick(trackIndex, clipKind, clipIndex);
    const std::uint64_t length = clipLengthTicks(trackIndex, clipKind, clipIndex);
    const int x = kTrackLabelWidth
        + static_cast<int>((start * static_cast<std::uint64_t>(kBarWidth)) / daw::TicksPerBar);
    const std::uint64_t widthTicks = std::max<std::uint64_t>(length, 1u);
    const int width = std::max(34, static_cast<int>(
        (widthTicks * static_cast<std::uint64_t>(kBarWidth)) / daw::TicksPerBar));
    const int y = kRulerHeight + trackIndex * kTrackHeight + 9;
    return QRect(x, y, width, kTrackHeight - 18);
}

void DawTimelineWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    const QColor background = palette().window().color();
    const QColor surface = palette().base().color();
    const QColor grid = palette().mid().color();
    const QColor ink = palette().text().color();
    const QColor muted = palette().mid().color();
    const QColor accent = palette().highlight().color();
    painter.fillRect(rect(), background);

    painter.fillRect(QRect(0, 0, width(), kRulerHeight), surface);
    painter.setPen(ink);
    painter.drawText(12, 20, "TRACK");
    const int bars = std::max(1, (width() - kTrackLabelWidth) / kBarWidth);
    for (int bar = 0; bar <= bars; ++bar) {
        const int x = kTrackLabelWidth + bar * kBarWidth;
        painter.setPen(grid);
        painter.drawLine(x, 0, x, height());
        if (bar < bars) {
            painter.setPen(ink);
            painter.drawText(x + 8, 20, QString::number(bar + 1));
        }
    }

    if (project_ == nullptr || project_->tracks.empty()) {
        painter.setPen(muted);
        painter.drawText(QRect(kTrackLabelWidth + 16, 48, width() - kTrackLabelWidth - 32, 64),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         "Добавь Audio Track или MIDI Track, затем перетащи сюда клипы.");
        return;
    }

    for (std::size_t trackIndex = 0u; trackIndex < project_->tracks.size(); ++trackIndex) {
        const auto& track = project_->tracks[trackIndex];
        const int y = kRulerHeight + static_cast<int>(trackIndex) * kTrackHeight;
        painter.fillRect(QRect(0, y, width(), kTrackHeight),
                         static_cast<int>(trackIndex) % 2 == 0 ? surface : background);
        painter.setPen(grid);
        painter.drawLine(0, y + kTrackHeight - 1, width(), y + kTrackHeight - 1);
        painter.setPen(static_cast<int>(trackIndex) == selectedTrackIndex_ ? accent : ink);
        painter.drawText(QRect(12, y + 8, kTrackLabelWidth - 24, 22),
                         Qt::AlignLeft | Qt::AlignVCenter, fromUtf8(track.name));
        painter.setPen(muted);
        const QString kind = track.kind == daw::TrackKind::Audio ? "AUDIO" : "MIDI";
        QString state;
        if (track.muted) state += "  MUTE";
        if (track.solo) state += "  SOLO";
        painter.drawText(QRect(12, y + 34, kTrackLabelWidth - 24, 18),
                         Qt::AlignLeft | Qt::AlignVCenter, kind + state);

        for (std::size_t clipIndex = 0u; clipIndex < track.audioClips.size(); ++clipIndex) {
            const QRect bounds = clipRectangle(static_cast<int>(trackIndex), 0,
                                                static_cast<int>(clipIndex));
            const bool selected = static_cast<int>(trackIndex) == selectedTrackIndex_
                && selectedClipKind_ == 0 && static_cast<int>(clipIndex) == selectedClipIndex_;
            const QColor fill = selected ? accent : QColor(64, 133, 172);
            painter.setPen(QPen(selected ? palette().brightText().color() : fill.darker(135),
                                selected ? 2.0 : 1.0));
            painter.setBrush(fill);
            painter.drawRoundedRect(bounds, 5, 5);
            painter.setPen(selected ? palette().brightText().color() : QColor(248, 250, 252));
            painter.drawText(bounds.adjusted(9, 4, -7, -4),
                             Qt::AlignLeft | Qt::AlignVCenter,
                             fromUtf8(track.audioClips[clipIndex].name));
        }
        for (std::size_t clipIndex = 0u; clipIndex < track.midiClips.size(); ++clipIndex) {
            const QRect bounds = clipRectangle(static_cast<int>(trackIndex), 1,
                                                static_cast<int>(clipIndex));
            const bool selected = static_cast<int>(trackIndex) == selectedTrackIndex_
                && selectedClipKind_ == 1 && static_cast<int>(clipIndex) == selectedClipIndex_;
            const QColor fill = selected ? accent : QColor(173, 128, 52);
            painter.setPen(QPen(selected ? palette().brightText().color() : fill.darker(135),
                                selected ? 2.0 : 1.0));
            painter.setBrush(fill);
            painter.drawRoundedRect(bounds, 5, 5);
            painter.setPen(QColor(255, 250, 235));
            painter.drawText(bounds.adjusted(9, 4, -7, -4),
                             Qt::AlignLeft | Qt::AlignVCenter,
                             fromUtf8(track.midiClips[clipIndex].name));
        }
    }
}

void DawTimelineWidget::mousePressEvent(QMouseEvent* event) {
    if (project_ == nullptr || event->button() != Qt::LeftButton
        || event->position().y() < kRulerHeight) {
        QWidget::mousePressEvent(event);
        return;
    }
    const QPoint position = event->position().toPoint();
    const int trackIndex = (position.y() - kRulerHeight) / kTrackHeight;
    if (trackIndex < 0 || trackIndex >= static_cast<int>(project_->tracks.size())) return;

    selectedTrackIndex_ = trackIndex;
    selectedClipKind_ = -1;
    selectedClipIndex_ = -1;
    const auto& track = project_->tracks[static_cast<std::size_t>(trackIndex)];
    if (track.kind == daw::TrackKind::Audio) {
        for (std::size_t index = 0u; index < track.audioClips.size(); ++index) {
            if (clipRectangle(trackIndex, 0, static_cast<int>(index)).contains(position)) {
                selectedClipKind_ = 0;
                selectedClipIndex_ = static_cast<int>(index);
                break;
            }
        }
    } else {
        for (std::size_t index = 0u; index < track.midiClips.size(); ++index) {
            if (clipRectangle(trackIndex, 1, static_cast<int>(index)).contains(position)) {
                selectedClipKind_ = 1;
                selectedClipIndex_ = static_cast<int>(index);
                break;
            }
        }
    }
    if (selectedClipKind_ >= 0) {
        dragStartX_ = position.x();
        dragOriginalTick_ = clipStartTick(selectedTrackIndex_, selectedClipKind_, selectedClipIndex_);
        dragging_ = true;
        dragChanged_ = false;
        setCursor(Qt::ClosedHandCursor);
    } else {
        dragging_ = false;
        setCursor(Qt::ArrowCursor);
    }
    emit selectionChanged(selectedTrackIndex_, selectedClipKind_, selectedClipIndex_);
    update();
}

void DawTimelineWidget::mouseMoveEvent(QMouseEvent* event) {
    if (!dragging_ || project_ == nullptr
        || !(event->buttons() & Qt::LeftButton)) {
        QWidget::mouseMoveEvent(event);
        return;
    }
    const int deltaX = event->position().toPoint().x() - dragStartX_;
    const long double tickDelta = static_cast<long double>(deltaX)
        * static_cast<long double>(daw::TicksPerBar)
        / static_cast<long double>(kBarWidth);
    const std::int64_t snappedDelta = static_cast<std::int64_t>(
        std::llround(tickDelta / static_cast<long double>(kSnapTicks)))
        * static_cast<std::int64_t>(kSnapTicks);
    const std::int64_t desired = static_cast<std::int64_t>(dragOriginalTick_) + snappedDelta;
    const auto nextTick = static_cast<std::uint64_t>(std::max<std::int64_t>(0, desired));
    const auto currentTick = clipStartTick(selectedTrackIndex_, selectedClipKind_, selectedClipIndex_);
    if (nextTick != currentTick && !dragChanged_) {
        dragChanged_ = true;
        emit editAboutToStart();
    }
    moveSelectedClip(nextTick);
    update();
}

void DawTimelineWidget::mouseReleaseEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && dragging_) {
        dragging_ = false;
        setCursor(Qt::ArrowCursor);
        if (dragChanged_) {
            emit projectEdited();
            updateGeometry();
        }
        dragChanged_ = false;
    }
    QWidget::mouseReleaseEvent(event);
}

void DawTimelineWidget::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && selectedClipKind_ >= 0) {
        emit clipActivated(selectedTrackIndex_, selectedClipKind_, selectedClipIndex_);
    }
    QWidget::mouseDoubleClickEvent(event);
}

void DawTimelineWidget::moveSelectedClip(std::uint64_t nextTick) {
    if (project_ == nullptr || selectedTrackIndex_ < 0
        || selectedTrackIndex_ >= static_cast<int>(project_->tracks.size())) return;
    const std::uint64_t length = clipLengthTicks(selectedTrackIndex_,
                                                 selectedClipKind_, selectedClipIndex_);
    if (length >= music::MaxTimelineTicks) return;
    const std::uint64_t maximumStart = music::MaxTimelineTicks - length;
    nextTick = std::min(nextTick, maximumStart);
    auto& track = project_->tracks[static_cast<std::size_t>(selectedTrackIndex_)];
    if (selectedClipKind_ == 0 && selectedClipIndex_ >= 0
        && selectedClipIndex_ < static_cast<int>(track.audioClips.size())) {
        track.audioClips[static_cast<std::size_t>(selectedClipIndex_)].startTick = nextTick;
    } else if (selectedClipKind_ == 1 && selectedClipIndex_ >= 0
               && selectedClipIndex_ < static_cast<int>(track.midiClips.size())) {
        track.midiClips[static_cast<std::size_t>(selectedClipIndex_)].startTick = nextTick;
    }
}

DawStudioDialog::DawStudioDialog(QWidget* parent) : QDialog(parent) {
    project_.name = "Untitled";
    project_.timeline.sampleRate = 48000u;
    project_.timeline.fallbackTempo = 93.0;
    setWindowTitle("Ventu — Session Studio");
    setMinimumSize(1100, 680);
    resize(1480, 900);
    buildUi();
    rebuildTimeline();
    updateInspector();
}

void DawStudioDialog::closeEvent(QCloseEvent* event) {
    if (!dirty_) {
        event->accept();
        return;
    }
    const auto choice = QMessageBox::question(
        this, "Несохранённый проект",
        "Сохранить изменения текущего проекта перед закрытием студии?",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);
    if (choice == QMessageBox::Cancel) {
        event->ignore();
        return;
    }
    if (choice == QMessageBox::Save) {
        saveProject();
        if (dirty_) {
            event->ignore();
            return;
        }
    }
    event->accept();
}
void DawStudioDialog::buildUi() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 14);
    root->setSpacing(10);

    auto* heading = new QLabel("VENTU  /  SESSION STUDIO", this);
    heading->setObjectName("dialogHeading");
    auto* subtitle = new QLabel(
        "OFFLINE MULTITRACK  ·  MIDI ARRANGEMENT  ·  MIXER  ·  NON-DESTRUCTIVE SOURCE CLIPS",
        this);
    subtitle->setObjectName("dialogSubtitle");
    root->addWidget(heading);
    root->addWidget(subtitle);

    auto* actions = new QHBoxLayout();
    const auto addAction = [this, actions](const QString& text,
                                           const std::function<void()>& callback) {
        auto* button = makeButton(text, this);
        actions->addWidget(button);
        connect(button, &QPushButton::clicked, this, callback);
        return button;
    };
    addAction("Новый", [this] { newProject(); });
    addAction("Открыть…", [this] { openProject(); });
    addAction("Сохранить", [this] { saveProject(); });
    undoButton_ = addAction("↶ Undo", [this] { undo(); });
    redoButton_ = addAction("↷ Redo", [this] { redo(); });
    addAction("+ Audio", [this] { addTrack(daw::TrackKind::Audio); });
    addAction("+ MIDI", [this] { addTrack(daw::TrackKind::Midi); });
    addAction("Master Bus", [this] {
        selectedTrackIndex_ = -1;
        selectedClipKind_ = -1;
        selectedClipIndex_ = -1;
        timeline_->setSelection(-1, -1, -1);
        updateInspector();
    });
    addAction("Импорт WAV", [this] { importAudio(); });
    addAction("MIDI Clip", [this] { addMidiClip(); });
    addAction("Piano Roll", [this] { editSelectedMidiClip(); });
    addAction("FX Insert", [this] { addEffect(); });
    addAction("Automation", [this] { addAutomationPoint(); });
    addAction("Удалить", [this] { removeSelection(); });
    addAction("Render WAV", [this] { renderMixdown(); });
    addAction("Export MIDI", [this] { exportMidi(); });
    root->addLayout(actions);

    auto* settings = new QHBoxLayout();
    auto* tempoLabel = new QLabel("TEMPO / BPM", this);
    tempoBox_ = new QDoubleSpinBox(this);
    tempoBox_->setRange(30.0, 300.0);
    tempoBox_->setDecimals(1);
    tempoBox_->setSingleStep(0.5);
    tempoBox_->setValue(project_.timeline.fallbackTempo);
    tempoBox_->setMinimumWidth(100);
    tempoBox_->setAccessibleName("Project tempo");
    settings->addWidget(tempoLabel);
    settings->addWidget(tempoBox_);

    auto* rateLabel = new QLabel("SAMPLE RATE", this);
    sampleRateBox_ = new QComboBox(this);
    sampleRateBox_->addItems({"22050", "44100", "48000", "96000"});
    sampleRateBox_->setCurrentText("48000");
    sampleRateBox_->setMinimumWidth(110);
    sampleRateBox_->setAccessibleName("Project sample rate");
    settings->addWidget(rateLabel);
    settings->addWidget(sampleRateBox_);
    settings->addStretch(1);
    auto* engineNote = new QLabel(
        "LOCAL OFFLINE ENGINE  /  PCM16 · PCM24 · FLOAT32  /  NO DEVICE OR VST HOST CLAIM",
        this);
    engineNote->setObjectName("dialogNote");
    settings->addWidget(engineNote);
    root->addLayout(settings);

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    timelineScroll_ = new QScrollArea(splitter);
    timelineScroll_->setWidgetResizable(false);
    timelineScroll_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    timelineScroll_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    timeline_ = new DawTimelineWidget(timelineScroll_);
    timelineScroll_->setWidget(timeline_);
    splitter->addWidget(timelineScroll_);

    auto* inspector = new QGroupBox("CHANNEL INSPECTOR", splitter);
    inspector->setMinimumWidth(260);
    inspector->setMaximumWidth(330);
    auto* inspectorLayout = new QVBoxLayout(inspector);
    selectedItemLabel_ = new QLabel("Выбери дорожку на таймлайне.", inspector);
    selectedItemLabel_->setWordWrap(true);
    selectedItemLabel_->setObjectName("dialogNote");
    inspectorLayout->addWidget(selectedItemLabel_);

    auto* form = new QFormLayout();
    gainBox_ = new QDoubleSpinBox(inspector);
    gainBox_->setRange(-60.0, 12.0);
    gainBox_->setDecimals(1);
    gainBox_->setSuffix(" dB");
    gainBox_->setSingleStep(0.5);
    panBox_ = new QDoubleSpinBox(inspector);
    panBox_->setRange(-1.0, 1.0);
    panBox_->setDecimals(2);
    panBox_->setSingleStep(0.05);
    form->addRow("Gain", gainBox_);
    form->addRow("Pan", panBox_);
    inspectorLayout->addLayout(form);

    muteCheck_ = new QCheckBox("Mute", inspector);
    soloCheck_ = new QCheckBox("Solo", inspector);
    inspectorLayout->addWidget(muteCheck_);
    inspectorLayout->addWidget(soloCheck_);

    auto* insertHeading = new QLabel("INSERT RACK  /  BUILT-IN DSP", inspector);
    insertHeading->setObjectName("dialogSectionTitle");
    inspectorLayout->addWidget(insertHeading);
    insertsList_ = new QListWidget(inspector);
    insertsList_->setMinimumHeight(112);
    insertsList_->setAccessibleName("Channel effect insert rack");
    inspectorLayout->addWidget(insertsList_, 1);
    auto* insertActions = new QHBoxLayout();
    editFxButton_ = makeButton("Параметры", inspector);
    removeFxButton_ = makeButton("Удалить FX", inspector);
    insertActions->addWidget(editFxButton_);
    insertActions->addWidget(removeFxButton_);
    inspectorLayout->addLayout(insertActions);

    auto* mixerHelp = new QLabel(
        "Gain automation заменяет статический фейдер на отмеченных точках. "
        "FX Insert добавляет встроенный offline-процессор в выбранный канал.",
        inspector);
    mixerHelp->setWordWrap(true);
    mixerHelp->setObjectName("dialogNote");
    inspectorLayout->addWidget(mixerHelp);
    inspectorLayout->addStretch(1);
    splitter->addWidget(inspector);
    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 0);
    root->addWidget(splitter, 1);

    statusLabel_ = new QLabel("READY  /  пустой проект", this);
    statusLabel_->setObjectName("dialogStatus");
    root->addWidget(statusLabel_);

    connect(timeline_, &DawTimelineWidget::selectionChanged,
            this, &DawStudioDialog::selectClip);
    connect(timeline_, &DawTimelineWidget::editAboutToStart,
            this, &DawStudioDialog::pushUndoSnapshot);
    connect(timeline_, &DawTimelineWidget::projectEdited, this, [this] {
        markChanged("Клип перемещён по сетке 1/16.");
        rebuildTimeline();
    });
    connect(timeline_, &DawTimelineWidget::clipActivated, this,
            [this](int track, int kind, int clip) {
                selectClip(track, kind, clip);
                if (kind == 1) editSelectedMidiClip();
            });
    connect(tempoBox_, &QDoubleSpinBox::editingFinished,
            this, &DawStudioDialog::chooseTempo);
    connect(sampleRateBox_, &QComboBox::currentTextChanged, this, [this](const QString& value) {
        bool ok = false;
        const uint rate = value.toUInt(&ok);
        if (!ok || rate == project_.timeline.sampleRate) return;
        pushUndoSnapshot();
        project_.timeline.sampleRate = rate;
        markChanged("Частота дискретизации проекта изменена.");
    });
    connect(insertsList_, &QListWidget::itemDoubleClicked,
            this, [this](QListWidgetItem*) { editSelectedEffect(); });
    connect(editFxButton_, &QPushButton::clicked,
            this, &DawStudioDialog::editSelectedEffect);
    connect(removeFxButton_, &QPushButton::clicked,
            this, &DawStudioDialog::removeSelectedEffect);

    connect(gainBox_, &QDoubleSpinBox::valueChanged, this, [this](double value) {
        if (updatingInspector_ || selectedTrackIndex_ < 0
            || selectedTrackIndex_ >= static_cast<int>(project_.tracks.size())) return;
        pushUndoSnapshot();
        project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)].gainDb = value;
        markChanged("Фейдер дорожки обновлён.");
    });
    connect(panBox_, &QDoubleSpinBox::valueChanged, this, [this](double value) {
        if (updatingInspector_ || selectedTrackIndex_ < 0
            || selectedTrackIndex_ >= static_cast<int>(project_.tracks.size())) return;
        pushUndoSnapshot();
        project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)].pan = value;
        markChanged("Панорама дорожки обновлена.");
    });
    connect(muteCheck_, &QCheckBox::toggled, this, [this](bool checked) {
        if (updatingInspector_ || selectedTrackIndex_ < 0
            || selectedTrackIndex_ >= static_cast<int>(project_.tracks.size())) return;
        pushUndoSnapshot();
        project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)].muted = checked;
        markChanged("Mute изменён.");
    });
    connect(soloCheck_, &QCheckBox::toggled, this, [this](bool checked) {
        if (updatingInspector_ || selectedTrackIndex_ < 0
            || selectedTrackIndex_ >= static_cast<int>(project_.tracks.size())) return;
        pushUndoSnapshot();
        project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)].solo = checked;
        markChanged("Solo изменён.");
    });
}

void DawStudioDialog::rebuildTimeline() {
    if (timeline_ != nullptr) {
        timeline_->setProject(&project_);
        timeline_->setSelection(selectedTrackIndex_, selectedClipKind_, selectedClipIndex_);
        timeline_->resize(timeline_->sizeHint());
    }
    updateInspector();
}

void DawStudioDialog::updateInspector() {
    updatingInspector_ = true;
    const bool validTrack = selectedTrackIndex_ >= 0
        && selectedTrackIndex_ < static_cast<int>(project_.tracks.size());
    gainBox_->setEnabled(validTrack);
    panBox_->setEnabled(validTrack);
    muteCheck_->setEnabled(validTrack);
    soloCheck_->setEnabled(validTrack);
    const std::vector<AudioPluginChainItem>* activeInserts = &project_.masterInserts;
    if (validTrack) {
        const auto& track = project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)];
        activeInserts = &track.inserts;
        selectedItemLabel_->setText(QString("%1\n%2  /  %3")
            .arg(fromUtf8(track.name))
            .arg(track.kind == daw::TrackKind::Audio ? "AUDIO" : "MIDI")
            .arg(fromUtf8(track.id)));
        {
            const QSignalBlocker blocker(gainBox_);
            gainBox_->setValue(track.gainDb);
        }
        {
            const QSignalBlocker blocker(panBox_);
            panBox_->setValue(track.pan);
        }
        {
            const QSignalBlocker blocker(muteCheck_);
            muteCheck_->setChecked(track.muted);
        }
        {
            const QSignalBlocker blocker(soloCheck_);
            soloCheck_->setChecked(track.solo);
        }
    } else {
        selectedItemLabel_->setText("MASTER INSERT RACK\nMaster output processing");
    }
    insertsList_->clear();
    for (std::size_t index = 0u; index < activeInserts->size(); ++index) {
        const auto& insert = (*activeInserts)[index];
        const auto* descriptor = findAudioPlugin(insert.pluginId);
        const QString name = descriptor == nullptr
            ? fromUtf8(insert.pluginId) : fromUtf8(descriptor->name);
        auto* item = new QListWidgetItem(
            QString("%1  /  %2").arg(index + 1u).arg(name), insertsList_);
        item->setData(Qt::UserRole, fromUtf8(insert.pluginId));
    }
    const bool hasInsert = !activeInserts->empty();
    insertsList_->setEnabled(hasInsert);
    editFxButton_->setEnabled(hasInsert);
    removeFxButton_->setEnabled(hasInsert);
    undoButton_->setEnabled(!undoStack_.empty());
    redoButton_->setEnabled(!redoStack_.empty());
    updatingInspector_ = false;
}

void DawStudioDialog::updateStatus(const QString& message) {
    const QString state = dirty_ ? "MODIFIED" : "SAVED";
    const QString projectName = fromUtf8(project_.name);
    statusLabel_->setText(QString("%1  /  %2  /  %3")
        .arg(state, projectName, message.isEmpty() ? "LOCAL OFFLINE SESSION" : message));
    setWindowTitle(QString("Ventu — %1%2")
        .arg(projectName, dirty_ ? " *" : ""));
}

void DawStudioDialog::pushUndoSnapshot() {
    undoStack_.push_back(project_);
    if (undoStack_.size() > 128u) undoStack_.erase(undoStack_.begin());
    redoStack_.clear();
    updateInspector();
}

void DawStudioDialog::undo() {
    if (undoStack_.empty()) return;
    redoStack_.push_back(project_);
    project_ = std::move(undoStack_.back());
    undoStack_.pop_back();
    dirty_ = true;
    selectedTrackIndex_ = -1;
    selectedClipKind_ = -1;
    selectedClipIndex_ = -1;
    {
        const QSignalBlocker blocker(tempoBox_);
        tempoBox_->setValue(project_.timeline.fallbackTempo);
    }
    {
        const QSignalBlocker blocker(sampleRateBox_);
        sampleRateBox_->setCurrentText(QString::number(project_.timeline.sampleRate));
    }
    rebuildTimeline();
    updateStatus("Undo выполнен.");
}

void DawStudioDialog::redo() {
    if (redoStack_.empty()) return;
    undoStack_.push_back(project_);
    project_ = std::move(redoStack_.back());
    redoStack_.pop_back();
    dirty_ = true;
    selectedTrackIndex_ = -1;
    selectedClipKind_ = -1;
    selectedClipIndex_ = -1;
    {
        const QSignalBlocker blocker(tempoBox_);
        tempoBox_->setValue(project_.timeline.fallbackTempo);
    }
    {
        const QSignalBlocker blocker(sampleRateBox_);
        sampleRateBox_->setCurrentText(QString::number(project_.timeline.sampleRate));
    }
    rebuildTimeline();
    updateStatus("Redo выполнен.");
}

void DawStudioDialog::newProject() {
    if (dirty_) {
        const auto choice = QMessageBox::question(
            this, "Новый проект", "Сохранить изменения текущего проекта перед созданием нового?",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
        if (choice == QMessageBox::Cancel) return;
        if (choice == QMessageBox::Save) {
            saveProject();
            if (dirty_) return;
        }
    }
    project_ = daw::Project{};
    project_.name = "Untitled";
    project_.timeline.sampleRate = 48000u;
    project_.timeline.fallbackTempo = 93.0;
    undoStack_.clear();
    redoStack_.clear();
    selectedTrackIndex_ = -1;
    selectedClipKind_ = -1;
    selectedClipIndex_ = -1;
    projectPath_.clear();
    dirty_ = false;
    {
        const QSignalBlocker blocker(tempoBox_);
        tempoBox_->setValue(project_.timeline.fallbackTempo);
    }
    {
        const QSignalBlocker blocker(sampleRateBox_);
        sampleRateBox_->setCurrentText("48000");
    }
    rebuildTimeline();
    updateStatus("Новый пустой проект.");
}

void DawStudioDialog::addTrack(daw::TrackKind kind) {
    if (project_.tracks.size() >= daw::MaxTracks) {
        QMessageBox::warning(this, "Лимит дорожек", "Проект поддерживает не более 64 дорожек.");
        return;
    }
    bool accepted = false;
    const QString defaultName = kind == daw::TrackKind::Audio
        ? QString("Audio %1").arg(project_.tracks.size() + 1u)
        : QString("MIDI %1").arg(project_.tracks.size() + 1u);
    const QString name = QInputDialog::getText(
        this, "Новая дорожка", "Название:", QLineEdit::Normal, defaultName, &accepted).trimmed();
    if (!accepted || name.isEmpty()) return;

    pushUndoSnapshot();
    daw::Track track;
    const QString prefix = kind == daw::TrackKind::Audio ? "audio-" : "midi-";
    track.id = utf8(prefix + QString::number(project_.tracks.size() + 1u));
    track.name = utf8(name);
    track.kind = kind;
    project_.tracks.push_back(std::move(track));
    selectedTrackIndex_ = static_cast<int>(project_.tracks.size()) - 1;
    selectedClipKind_ = -1;
    selectedClipIndex_ = -1;
    rebuildTimeline();
    markChanged("Дорожка добавлена.");
}

void DawStudioDialog::importAudio() {
    const QString fileName = QFileDialog::getOpenFileName(
        this, "Импорт WAV в проект", QString(),
        "WAV audio (*.wav *.wave);;All files (*.*)");
    if (fileName.isEmpty()) return;

    const bool selectedAudioTrack = selectedTrackIndex_ >= 0
        && selectedTrackIndex_ < static_cast<int>(project_.tracks.size())
        && project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)].kind == daw::TrackKind::Audio;
    if (!selectedAudioTrack && project_.tracks.size() >= daw::MaxTracks) {
        QMessageBox::warning(this, "Лимит дорожек", "Проект поддерживает не более 64 дорожек.");
        return;
    }

    AudioSuiteBuffer source;
    std::string error;
    const auto sourcePath = pathFromQString(fileName);
    if (!loadWav(sourcePath, source, error) || !source.valid()) {
        QMessageBox::warning(this, "Не удалось импортировать WAV", fromUtf8(error));
        return;
    }
    if (source.frames() == 0u || source.frames() > daw::MaxRenderFrames
        || source.sampleRate <= 0) {
        QMessageBox::warning(this, "WAV не поддерживается",
                             "Размер файла или частота дискретизации выходят за лимиты движка.");
        return;
    }

    bool accepted = false;
    const int startBar = QInputDialog::getInt(
        this, "Положение клипа", "Начальный такт:", 1, 1, 8192, 1, &accepted);
    if (!accepted) return;
    const std::uint64_t startTick = static_cast<std::uint64_t>(startBar - 1)
        * daw::TicksPerBar;
    const double durationSeconds = static_cast<double>(source.frames())
        / static_cast<double>(source.sampleRate);
    const double localTempo = project_.timeline.tempoMap.empty()
        ? project_.timeline.fallbackTempo : project_.timeline.tempoMap.front().bpm;
    const long double lengthTicksFloat = static_cast<long double>(durationSeconds)
        * static_cast<long double>(localTempo)
        * static_cast<long double>(music::TicksPerQuarter) / 60.0L;
    if (!std::isfinite(static_cast<double>(lengthTicksFloat)) || lengthTicksFloat < 1.0L
        || lengthTicksFloat > static_cast<long double>(music::MaxTimelineTicks - startTick)) {
        QMessageBox::warning(this, "Клип слишком длинный",
                             "Длина аудиоклипа превышает границу музыкальной шкалы.");
        return;
    }

    pushUndoSnapshot();
    if (!selectedAudioTrack) {
        daw::Track track;
        track.id = "audio-" + std::to_string(project_.tracks.size() + 1u);
        track.name = utf8(QFileInfo(fileName).completeBaseName());
        track.kind = daw::TrackKind::Audio;
        project_.tracks.push_back(std::move(track));
        selectedTrackIndex_ = static_cast<int>(project_.tracks.size()) - 1;
    }

    auto& target = project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)];
    daw::AudioClip clip;
    clip.id = "audio-clip-" + std::to_string(target.audioClips.size() + 1u);
    clip.name = utf8(QFileInfo(fileName).completeBaseName());
    clip.sourcePath = sourcePath;
    clip.startTick = startTick;
    clip.displayLengthTicks = static_cast<std::uint64_t>(std::llround(lengthTicksFloat));
    clip.sourceLengthFrames = source.frames();
    clip.sourceSampleRate = static_cast<std::uint32_t>(source.sampleRate);
    target.audioClips.push_back(std::move(clip));
    selectedClipKind_ = 0;
    selectedClipIndex_ = static_cast<int>(target.audioClips.size()) - 1;
    rebuildTimeline();
    markChanged("WAV добавлен как недеструктивный аудиоклип.");
}

void DawStudioDialog::addMidiClip() {
    if (selectedTrackIndex_ < 0
        || selectedTrackIndex_ >= static_cast<int>(project_.tracks.size())
        || project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)].kind != daw::TrackKind::Midi) {
        QMessageBox::information(this, "MIDI Clip", "Сначала выбери MIDI-дорожку.");
        return;
    }
    bool accepted = false;
    const int startBar = QInputDialog::getInt(
        this, "Новый MIDI-клип", "Начальный такт:", 1, 1, 8192, 1, &accepted);
    if (!accepted) return;
    const int bars = QInputDialog::getInt(
        this, "Длина MIDI-клипа", "Количество тактов:", 4, 1, 128, 1, &accepted);
    if (!accepted) return;
    const std::uint64_t startTick = static_cast<std::uint64_t>(startBar - 1)
        * daw::TicksPerBar;
    const std::uint64_t lengthTicks = static_cast<std::uint64_t>(bars) * daw::TicksPerBar;
    if (startTick + lengthTicks > music::MaxTimelineTicks) {
        QMessageBox::warning(this, "MIDI Clip", "Клип выходит за границу музыкальной шкалы.");
        return;
    }

    pushUndoSnapshot();
    auto& track = project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)];
    daw::MidiClip clip;
    clip.id = "midi-clip-" + std::to_string(track.midiClips.size() + 1u);
    clip.name = "MIDI Phrase";
    clip.startTick = startTick;
    clip.lengthTicks = lengthTicks;
    track.midiClips.push_back(std::move(clip));
    selectedClipKind_ = 1;
    selectedClipIndex_ = static_cast<int>(track.midiClips.size()) - 1;
    rebuildTimeline();
    markChanged("MIDI-клип создан.");
    editSelectedMidiClip();
}

void DawStudioDialog::editSelectedMidiClip() {
    if (selectedClipKind_ != 1 || selectedTrackIndex_ < 0
        || selectedTrackIndex_ >= static_cast<int>(project_.tracks.size())) {
        QMessageBox::information(this, "Piano Roll", "Выбери MIDI-клип на таймлайне.");
        return;
    }
    auto& track = project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)];
    if (selectedClipIndex_ < 0
        || selectedClipIndex_ >= static_cast<int>(track.midiClips.size())) return;
    const int trackIndex = selectedTrackIndex_;
    const int clipIndex = selectedClipIndex_;
    const daw::MidiClip original = track.midiClips[static_cast<std::size_t>(clipIndex)];

    QDialog editor(this);
    editor.setWindowTitle(QString("Piano Roll — %1").arg(fromUtf8(original.name)));
    editor.resize(760, 480);
    auto* layout = new QVBoxLayout(&editor);
    auto* hint = new QLabel(
        "Ноты задаются в тактах и долях внутри клипа. Pitch: 0–127, velocity: 1–127, channel: 0–15.",
        &editor);
    hint->setWordWrap(true);
    layout->addWidget(hint);

    auto* table = new QTableWidget(&editor);
    table->setColumnCount(6);
    table->setHorizontalHeaderLabels({"Bar", "Beat", "Pitch", "Length (ticks)", "Velocity", "Channel"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    for (const auto& note : original.notes) {
        const int row = table->rowCount();
        table->insertRow(row);
        const auto noteBar = note.startTick / daw::TicksPerBar + 1u;
        const auto noteBeat = (note.startTick % daw::TicksPerBar)
            / music::TicksPerQuarter + 1u;
        setCell(table, row, 0, QString::number(noteBar));
        setCell(table, row, 1, QString::number(noteBeat));
        setCell(table, row, 2, QString::number(note.pitch));
        setCell(table, row, 3, QString::number(note.durationTicks));
        setCell(table, row, 4, QString::number(note.velocity));
        setCell(table, row, 5, QString::number(note.channel));
    }
    layout->addWidget(table, 1);

    auto* noteActions = new QHBoxLayout();
    auto* addNoteButton = makeButton("Добавить ноту", &editor);
    auto* removeNoteButton = makeButton("Удалить выделенные", &editor);
    noteActions->addWidget(addNoteButton);
    noteActions->addWidget(removeNoteButton);
    noteActions->addStretch(1);
    layout->addLayout(noteActions);
    connect(addNoteButton, &QPushButton::clicked, &editor, [table] {
        const int row = table->rowCount();
        table->insertRow(row);
        setCell(table, row, 0, "1");
        setCell(table, row, 1, "1");
        setCell(table, row, 2, "60");
        setCell(table, row, 3, QString::number(music::TicksPerQuarter));
        setCell(table, row, 4, "100");
        setCell(table, row, 5, "0");
    });
    connect(removeNoteButton, &QPushButton::clicked, &editor, [table] {
        const auto rows = table->selectionModel()->selectedRows();
        for (auto iterator = rows.crbegin(); iterator != rows.crend(); ++iterator)
            table->removeRow(iterator->row());
    });

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Save | QDialogButtonBox::Cancel, &editor);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::rejected, &editor, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &editor, [this, &editor, table, trackIndex, clipIndex] {
        daw::Project candidate = project_;
        auto& editedClip = candidate.tracks[static_cast<std::size_t>(trackIndex)]
            .midiClips[static_cast<std::size_t>(clipIndex)];
        editedClip.notes.clear();
        for (int row = 0; row < table->rowCount(); ++row) {
            bool barOk = false;
            bool beatOk = false;
            bool pitchOk = false;
            bool durationOk = false;
            bool velocityOk = false;
            bool channelOk = false;
            const auto cell = [table, row](int column) {
                const auto* item = table->item(row, column);
                return item == nullptr ? QString{} : item->text().trimmed();
            };
            const std::uint64_t bar = cell(0).toULongLong(&barOk);
            const std::uint64_t beat = cell(1).toULongLong(&beatOk);
            const int pitch = cell(2).toInt(&pitchOk);
            const std::uint64_t duration = cell(3).toULongLong(&durationOk);
            const int velocity = cell(4).toInt(&velocityOk);
            const int channel = cell(5).toInt(&channelOk);
            if (!barOk || !beatOk || !pitchOk || !durationOk || !velocityOk || !channelOk
                || bar == 0u || bar > 8192u || beat == 0u || beat > 4u
                || pitch < 0 || pitch > 127 || duration == 0u
                || velocity < 1 || velocity > 127 || channel < 0 || channel > 15) {
                QMessageBox::warning(&editor, "Некорректная нота",
                                     "Проверь такт, долю, высоту, длину, velocity и MIDI channel.");
                return;
            }
            const std::uint64_t startTick = (bar - 1u) * daw::TicksPerBar
                + (beat - 1u) * music::TicksPerQuarter;
            if (startTick > editedClip.lengthTicks
                || duration > editedClip.lengthTicks - startTick) {
                QMessageBox::warning(&editor, "Нота за пределами клипа",
                                     "Нота должна полностью находиться внутри MIDI-клипа.");
                return;
            }
            editedClip.notes.push_back({
                startTick, duration, static_cast<std::uint8_t>(pitch),
                static_cast<std::uint8_t>(velocity), static_cast<std::uint8_t>(channel)
            });
        }
        std::string validationError;
        if (!daw::validate(candidate, validationError)) {
            QMessageBox::warning(&editor, "Piano Roll", fromUtf8(validationError));
            return;
        }
        pushUndoSnapshot();
        project_ = std::move(candidate);
        selectedTrackIndex_ = trackIndex;
        selectedClipKind_ = 1;
        selectedClipIndex_ = clipIndex;
        editor.accept();
        markChanged(QString("Piano Roll: %1 нот.").arg(
            project_.tracks[static_cast<std::size_t>(trackIndex)]
                .midiClips[static_cast<std::size_t>(clipIndex)].notes.size()));
        rebuildTimeline();
    });
    editor.exec();
}

void DawStudioDialog::addEffect() {
    QStringList names;
    for (const auto& plugin : audioPluginCatalog())
        names.push_back(fromUtf8(plugin.name));
    bool accepted = false;
    const QString choice = QInputDialog::getItem(
        this, "FX Insert", "Встроенный offline-процессор:", names, 0, false, &accepted);
    if (!accepted || choice.isEmpty()) return;
    const auto selected = std::find_if(audioPluginCatalog().begin(), audioPluginCatalog().end(),
        [&](const AudioPluginDescriptor& item) { return fromUtf8(item.name) == choice; });
    if (selected == audioPluginCatalog().end()) return;

    pushUndoSnapshot();
    AudioPluginChainItem insert;
    insert.pluginId = selected->id;
    if (selectedTrackIndex_ >= 0
        && selectedTrackIndex_ < static_cast<int>(project_.tracks.size())) {
        project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)].inserts.push_back(insert);
        markChanged(QString("FX Insert добавлен: %1.").arg(choice));
        rebuildTimeline();
    } else {
        project_.masterInserts.push_back(insert);
        markChanged(QString("Master FX добавлен: %1.").arg(choice));
        rebuildTimeline();
    }
}

void DawStudioDialog::editSelectedEffect() {
    const bool selectedTrack = selectedTrackIndex_ >= 0
        && selectedTrackIndex_ < static_cast<int>(project_.tracks.size());
    auto& chain = selectedTrack
        ? project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)].inserts
        : project_.masterInserts;
    const int row = insertsList_->currentRow();
    if (row < 0 || row >= static_cast<int>(chain.size())) return;
    const AudioPluginChainItem current = chain[static_cast<std::size_t>(row)];
    const auto* descriptor = findAudioPlugin(current.pluginId);
    const QString name = descriptor == nullptr ? fromUtf8(current.pluginId) : fromUtf8(descriptor->name);

    QDialog editor(this);
    editor.setWindowTitle(QString("FX Parameters — %1").arg(name));
    auto* layout = new QVBoxLayout(&editor);
    auto* form = new QFormLayout();
    const auto addControl = [&editor, form](const QString& label, float value) {
        auto* control = new QDoubleSpinBox(&editor);
        control->setRange(0.0, 1.0);
        control->setDecimals(2);
        control->setSingleStep(0.05);
        control->setValue(value);
        form->addRow(label, control);
        return control;
    };
    auto* amount = addControl("Amount", current.parameters.amount);
    auto* wet = addControl("Wet", current.parameters.wet);
    auto* rate = addControl("Rate", current.parameters.rate);
    auto* tone = addControl("Tone", current.parameters.tone);
    auto* width = addControl("Width", current.parameters.width);
    layout->addLayout(form);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &editor);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &editor, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &editor, &QDialog::reject);
    if (editor.exec() != QDialog::Accepted) return;

    pushUndoSnapshot();
    auto& updatedChain = selectedTrack
        ? project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)].inserts
        : project_.masterInserts;
    if (row >= static_cast<int>(updatedChain.size())) return;
    auto& parameters = updatedChain[static_cast<std::size_t>(row)].parameters;
    parameters.amount = static_cast<float>(amount->value());
    parameters.wet = static_cast<float>(wet->value());
    parameters.rate = static_cast<float>(rate->value());
    parameters.tone = static_cast<float>(tone->value());
    parameters.width = static_cast<float>(width->value());
    markChanged(QString("FX обновлён: %1.").arg(name));
    rebuildTimeline();
}

void DawStudioDialog::removeSelectedEffect() {
    const bool selectedTrack = selectedTrackIndex_ >= 0
        && selectedTrackIndex_ < static_cast<int>(project_.tracks.size());
    auto& chain = selectedTrack
        ? project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)].inserts
        : project_.masterInserts;
    const int row = insertsList_->currentRow();
    if (row < 0 || row >= static_cast<int>(chain.size())) return;
    const auto* descriptor = findAudioPlugin(chain[static_cast<std::size_t>(row)].pluginId);
    const QString name = descriptor == nullptr ? "FX" : fromUtf8(descriptor->name);
    pushUndoSnapshot();
    auto& updatedChain = selectedTrack
        ? project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)].inserts
        : project_.masterInserts;
    if (row < static_cast<int>(updatedChain.size()))
        updatedChain.erase(updatedChain.begin() + row);
    markChanged(QString("FX удалён: %1.").arg(name));
    rebuildTimeline();
}
void DawStudioDialog::addAutomationPoint() {
    if (selectedTrackIndex_ < 0
        || selectedTrackIndex_ >= static_cast<int>(project_.tracks.size())) {
        QMessageBox::information(this, "Automation", "Выбери дорожку для автоматизации Gain.");
        return;
    }
    bool accepted = false;
    const int bar = QInputDialog::getInt(
        this, "Gain Automation", "Такт:", 1, 1, 8192, 1, &accepted);
    if (!accepted) return;
    const double gain = QInputDialog::getDouble(
        this, "Gain Automation", "Gain в dB:", 0.0, -60.0, 12.0, 1, &accepted);
    if (!accepted) return;
    const std::uint64_t tick = static_cast<std::uint64_t>(bar - 1) * daw::TicksPerBar;
    pushUndoSnapshot();
    auto& points = project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)].gainAutomation;
    const auto existing = std::find_if(points.begin(), points.end(),
        [tick](const daw::AutomationPoint& point) { return point.tick == tick; });
    if (existing != points.end()) existing->gainDb = gain;
    else points.push_back({tick, gain});
    std::sort(points.begin(), points.end(),
        [](const daw::AutomationPoint& left, const daw::AutomationPoint& right) {
            return left.tick < right.tick;
        });
    markChanged(QString("Gain Automation: bar %1 = %2 dB.").arg(bar).arg(gain, 0, 'f', 1));
}

void DawStudioDialog::removeSelection() {
    if (selectedTrackIndex_ < 0
        || selectedTrackIndex_ >= static_cast<int>(project_.tracks.size())) return;
    pushUndoSnapshot();
    auto& track = project_.tracks[static_cast<std::size_t>(selectedTrackIndex_)];
    if (selectedClipKind_ == 0 && selectedClipIndex_ >= 0
        && selectedClipIndex_ < static_cast<int>(track.audioClips.size())) {
        track.audioClips.erase(track.audioClips.begin() + selectedClipIndex_);
        markChanged("Аудиоклип удалён из аранжировки; исходный WAV не затронут.");
        selectedClipKind_ = -1;
        selectedClipIndex_ = -1;
    } else if (selectedClipKind_ == 1 && selectedClipIndex_ >= 0
               && selectedClipIndex_ < static_cast<int>(track.midiClips.size())) {
        track.midiClips.erase(track.midiClips.begin() + selectedClipIndex_);
        markChanged("MIDI-клип удалён.");
        selectedClipKind_ = -1;
        selectedClipIndex_ = -1;
    } else {
        project_.tracks.erase(project_.tracks.begin() + selectedTrackIndex_);
        selectedTrackIndex_ = -1;
        selectedClipKind_ = -1;
        selectedClipIndex_ = -1;
        markChanged("Дорожка удалена.");
    }
    rebuildTimeline();
}

void DawStudioDialog::saveProject() {
    QString path = projectPath_;
    if (path.isEmpty()) {
        path = QFileDialog::getSaveFileName(
            this, "Сохранить Ventu DAW Project", QString(),
            "Ventu DAW Project (*.ventudaw);;JSON (*.json)");
    }
    if (path.isEmpty()) return;
    std::string validationError;
    if (!daw::validate(project_, validationError)) {
        QMessageBox::warning(this, "Проект не сохранён", fromUtf8(validationError));
        return;
    }
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        QMessageBox::warning(this, "Проект не сохранён", file.errorString());
        return;
    }
    const QByteArray data = QJsonDocument(projectToJson(project_)).toJson(QJsonDocument::Indented);
    if (file.write(data) != data.size() || !file.commit()) {
        QMessageBox::warning(this, "Проект не сохранён", file.errorString());
        return;
    }
    projectPath_ = path;
    dirty_ = false;
    updateStatus(QString("Сохранено: %1").arg(QFileInfo(path).fileName()));
}

void DawStudioDialog::openProject() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Открыть Ventu DAW Project", projectPath_,
        "Ventu DAW Project (*.ventudaw *.json);;All files (*.*)");
    if (path.isEmpty()) return;
    if (dirty_) {
        const auto choice = QMessageBox::question(
            this, "Несохранённый проект",
            "Сохранить изменения текущего проекта перед открытием другого?",
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
            QMessageBox::Save);
        if (choice == QMessageBox::Cancel) return;
        if (choice == QMessageBox::Save) {
            saveProject();
            if (dirty_) return;
        }
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Проект не открыт", file.errorString());
        return;
    }
    constexpr qint64 maximumProjectBytes = 32 * 1024 * 1024;
    if (file.size() <= 0 || file.size() > maximumProjectBytes) {
        QMessageBox::warning(this, "Проект не открыт",
                             "Размер файла проекта должен быть от 1 байта до 32 MiB.");
        return;
    }
    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        QMessageBox::warning(this, "Повреждённый проект",
                             QString("JSON parse error: %1").arg(parseError.errorString()));
        return;
    }
    daw::Project loaded;
    QString errorText;
    if (!projectFromJson(document.object(), loaded, errorText)) {
        QMessageBox::warning(this, "Проект не открыт", errorText);
        return;
    }
    project_ = std::move(loaded);
    projectPath_ = path;
    dirty_ = false;
    undoStack_.clear();
    redoStack_.clear();
    selectedTrackIndex_ = -1;
    selectedClipKind_ = -1;
    selectedClipIndex_ = -1;
    {
        const QSignalBlocker blocker(tempoBox_);
        tempoBox_->setValue(project_.timeline.fallbackTempo);
    }
    {
        const QSignalBlocker blocker(sampleRateBox_);
        sampleRateBox_->setCurrentText(QString::number(project_.timeline.sampleRate));
    }
    rebuildTimeline();
    updateStatus(QString("Открыто: %1").arg(QFileInfo(path).fileName()));
}

void DawStudioDialog::renderMixdown() {
    std::string error;
    daw::RenderReport report;
    AudioSuiteBuffer audio;
    if (!daw::renderOffline(project_, audio, report, error)) {
        QMessageBox::warning(this, "Offline Render не выполнен", fromUtf8(error));
        return;
    }

    QString selectedFilter;
    const QString path = QFileDialog::getSaveFileName(
        this, "Экспорт стереомикса", QString(),
        "WAV 24-bit PCM (*.wav);;WAV 16-bit PCM (*.wav);;WAV 32-bit Float (*.wav)",
        &selectedFilter);
    if (path.isEmpty()) return;

    daw::WavEncoding encoding = daw::WavEncoding::Pcm24;
    if (selectedFilter.startsWith("WAV 16-bit")) encoding = daw::WavEncoding::Pcm16;
    else if (selectedFilter.startsWith("WAV 32-bit")) encoding = daw::WavEncoding::Float32;
    if (!daw::writeWav(pathFromQString(path), audio, encoding, error)) {
        QMessageBox::warning(this, "WAV export failed", fromUtf8(error));
        return;
    }

    const QString peak = QString::number(report.peak, 'f', 4);
    const QString rms = QString::number(report.rms, 'f', 4);
    QString message = QString("Рендер завершён.\\n%1 frames @ %2 Hz\\nPeak: %3  /  RMS: %4")
        .arg(report.frames).arg(report.sampleRate).arg(peak, rms);
    if (report.clipped) {
        message += "\\nВНИМАНИЕ: peak превышает 0 dBFS. Добавь limiter в Master FX или снизь уровни.";
    }
    QMessageBox resultBox(this);
    resultBox.setWindowTitle("Ventu Offline Render");
    resultBox.setText(message);
#ifdef VENTU_HAS_QT_MULTIMEDIA
    auto* auditionButton = resultBox.addButton("Прослушать микс", QMessageBox::ActionRole);
#endif
    resultBox.addButton(QMessageBox::Ok);
    resultBox.exec();
#ifdef VENTU_HAS_QT_MULTIMEDIA
    if (resultBox.clickedButton() == auditionButton) {
        AudioPlayerDialog player(this);
        player.openAndPlayFile(path);
        player.exec();
    }
#endif
    updateStatus(QString("WAV создан: %1").arg(QFileInfo(path).fileName()));
}

void DawStudioDialog::exportMidi() {
    const QString path = QFileDialog::getSaveFileName(
        this, "Экспорт MIDI", QString(), "Standard MIDI File (*.mid)");
    if (path.isEmpty()) return;
    std::string error;
    if (!daw::writeMidiFile(project_, pathFromQString(path), error)) {
        QMessageBox::warning(this, "MIDI export failed", fromUtf8(error));
        return;
    }
    updateStatus(QString("MIDI создан: %1").arg(QFileInfo(path).fileName()));
}

void DawStudioDialog::chooseTempo() {
    const double nextTempo = tempoBox_->value();
    if (std::abs(nextTempo - project_.timeline.fallbackTempo) < 0.0001) return;
    pushUndoSnapshot();
    project_.timeline.fallbackTempo = nextTempo;
    if (!project_.timeline.tempoMap.empty()) project_.timeline.tempoMap.front().bpm = nextTempo;
    markChanged(QString("Tempo: %1 BPM.").arg(nextTempo, 0, 'f', 1));
}

void DawStudioDialog::selectClip(int trackIndex, int clipKind, int clipIndex) {
    selectedTrackIndex_ = trackIndex;
    selectedClipKind_ = clipKind;
    selectedClipIndex_ = clipIndex;
    updateInspector();
}

void DawStudioDialog::markChanged(const QString& message) {
    dirty_ = true;
    updateStatus(message);
}

} // namespace ventu
