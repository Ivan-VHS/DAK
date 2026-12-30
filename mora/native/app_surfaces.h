#pragma once

#include <QString>

class QVBoxLayout;
class QWidget;

namespace DakAppSurfaces {

bool supports(const QString& applicationId);
void build(const QString& applicationId, QVBoxLayout* layout, QWidget* owner);

} // namespace DakAppSurfaces
