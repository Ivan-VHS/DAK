#pragma once

#include "system_pulse.hpp"

#include <QList>
#include <QString>
#include <QStringList>

class QWidget;

struct MoonTreachPulseComponent {
    QString id;
    QString name;
    QString state;
    QString detail;
    QStringList dependsOn;
};

struct MoonTreachPulseRisk {
    QString id;
    QString title;
    QString severity;
    QString summary;
    QStringList observedSignals;
};

struct MoonTreachPulseImprovement {
    QString id;
    QString title;
    QString priority;
    QString state;
    QString componentId;
    QString summary;
    QString source;
};

struct MoonTreachPulseSnapshot {
    QString observedAt;
    QString source;
    QString summary;
    QList<MoonTreachPulseComponent> components;
    QList<MoonTreachPulseRisk> risks;
    QList<MoonTreachPulseImprovement> improvements;
    int evidencedComponentCount = 0;
};

MoonTreachPulseSnapshot projectSystemPulseToMoonTreach(
    const SystemPulseSnapshot &pulse);

QWidget *createMoonTreachPulsePanel(QWidget *parent = nullptr);
