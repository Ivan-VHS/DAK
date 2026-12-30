#pragma once

#include <QUrl>
#include <QString>

namespace glassinecracks {

enum class AddressKind {
    Navigate,
    Search,
    Invalid
};

struct AddressResolution final {
    AddressKind kind{AddressKind::Invalid};
    QUrl url;
    QString error;
};

[[nodiscard]] AddressResolution resolve_address(const QString& input);

} // namespace glassinecracks
