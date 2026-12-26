#pragma once

#include "duck/runtime_capability_completion.h"

#include <QVector>
#include <QString>
#include <QStringList>

struct LinuxHostDevice {
    QString instanceId;
    QString name;
    QString provider;
    duck_rcc_device_class deviceClass = DUCK_RCC_CLASS_UNKNOWN;
    QStringList operations;
    bool bound = true;
};

/* Read-only, bounded enumeration of Linux sysfs metadata. No device nodes are opened. */
QVector<LinuxHostDevice> enumerate_linux_hardware_devices();
