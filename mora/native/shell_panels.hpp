#ifndef DAK_NATIVE_SHELL_PANELS_HPP
#define DAK_NATIVE_SHELL_PANELS_HPP

#include <QString>
#include <functional>

class QWidget;

bool supportsNativeShellPanel(const QString& applicationId);
QWidget* createNativeShellPanel(const QString& applicationId, QWidget* parent = nullptr);
void setNativeShellOpenHandler(std::function<void(const QString&)> handler);
void openNativeShellApplication(const QString& applicationId);

#endif