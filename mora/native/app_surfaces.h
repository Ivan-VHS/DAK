#pragma once

#include <QString>

class QVBoxLayout;
class QWidget;
class ReaperPolicyBridge;

namespace DakAppSurfaces {

bool supports(const QString& applicationId);
void build(const QString& applicationId, QVBoxLayout* layout, QWidget* owner,
           ReaperPolicyBridge* policy);

} // namespace DakAppSurfaces
