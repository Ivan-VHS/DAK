#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>

class QWidget;

namespace MoraOffice {

bool supportsFileExtension(const QString &workspace, const QString &extension);
bool decodeCsv(const QByteArray &bytes, QVector<QStringList> *rows, QString *error = nullptr);
QByteArray encodeCsv(const QVector<QStringList> &rows);
bool decodeDeck(const QByteArray &bytes, QStringList *slides, QString *error = nullptr);
QByteArray encodeDeck(const QStringList &slides);

void open(const QString &repositoryRoot, QWidget *parent);

} // namespace MoraOffice
