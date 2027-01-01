#pragma once

#include <QString>

class QWidget;

class NativeProductPanels final {
public:
    static bool handles(const QString &appId) noexcept;
    static void open(const QString &appId, const QString &appName,
                     const QString &repositoryRoot, QWidget *parent);
};
