#pragma once

#include <QWidget>

class SystemConstellationPanel final : public QWidget {
public:
    explicit SystemConstellationPanel(const QString &repositoryRoot, QWidget *parent = nullptr);
};
