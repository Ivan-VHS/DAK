#pragma once

class QString;
class QWidget;

namespace MoraV3Panels {
bool open(const QString &action, const QString &appId, const QString &appName, QWidget *parent);
}
