#pragma once

#include <QString>

class QWidget;

class SovereignApps final {
public:
    static void open(const QString &action, const QString &repositoryRoot, QWidget *parent);
};
