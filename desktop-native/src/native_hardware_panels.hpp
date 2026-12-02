#ifndef DAK_NATIVE_HARDWARE_PANELS_HPP
#define DAK_NATIVE_HARDWARE_PANELS_HPP

#include <QString>

class QWidget;

bool supportsNativeHardwarePanel(const QString& applicationId);
QWidget* createNativeHardwarePanel(const QString& applicationId, QWidget* parent = nullptr);

#endif