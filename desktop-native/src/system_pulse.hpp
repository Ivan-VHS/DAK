#pragma once

#include <QString>

class QPushButton;

class QWidget;

struct SystemPulseSnapshot {
    QString platform;
    QString processor;
    QString storage;
    QString display;
    QString state;
    QString explanation;
    QString updatedAt;
    QString observedAt;
    bool storageAvailable = false;
    int storageUsagePercent = -1;
    qint64 storageTotalBytes = 0;
    qint64 storageUsedBytes = 0;
    qint64 storageFreeBytes = 0;
};

SystemPulseSnapshot collectSystemPulse();
QWidget *createSystemPulsePanel(QWidget *parent = nullptr);
QPushButton *createSystemPulseIndicator(QWidget *parent = nullptr);
