#pragma once

#include <QWidget>
#include <QString>

class SystemConstellationPanel final : public QWidget {
public:
    explicit SystemConstellationPanel(const QString &repositoryRoot, QWidget *parent = nullptr);
};
