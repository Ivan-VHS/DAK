#pragma once

#include "musical_time.hpp"

#include <QJsonObject>
#include <QString>

namespace ventu::arrangement {

inline constexpr auto SchemaId = "ventusample.arrangement-timebase.v1";
inline constexpr int SchemaVersion = 1;

// The first durable project slice stores timing and named sections only.
// Media, tracks, clips, automation and device state are deliberately excluded.
QJsonObject toJson(const music::MusicalTimeline& timeline, QString& error);
bool fromJson(const QJsonObject& document, music::MusicalTimeline& restored,
              QString& error);
bool saveToFile(const QString& path, const music::MusicalTimeline& timeline,
                QString& error);
bool loadFromFile(const QString& path, music::MusicalTimeline& restored,
                  QString& error);

} // namespace ventu::arrangement
