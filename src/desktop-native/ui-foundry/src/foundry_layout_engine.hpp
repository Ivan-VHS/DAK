#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

class FoundryLayoutEngine final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    explicit FoundryLayoutEngine(QObject *parent = nullptr);
    QString lastError() const;

    Q_INVOKABLE QVariantList solve(
        const QVariantList &nodes,
        double width,
        double height,
        double scale = 1.0,
        const QVariantMap &safeArea = {});

signals:
    void lastErrorChanged();

private:
    void setError(const QString &message);
    QString lastError_;
};
