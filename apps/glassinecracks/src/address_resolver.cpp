#include "address_resolver.hpp"

#include <QRegularExpression>

#include <utility>
#include <QUrlQuery>

namespace glassinecracks {
namespace {

[[nodiscard]] AddressResolution invalid(QString message) {
    return {AddressKind::Invalid, {}, std::move(message)};
}

[[nodiscard]] AddressResolution search_for(const QString& query) {
    QUrl url(QStringLiteral("https://duckduckgo.com/"));
    QUrlQuery parameters;
    parameters.addQueryItem(QStringLiteral("q"), query);
    url.setQuery(parameters);
    return {AddressKind::Search, url, {}};
}

[[nodiscard]] bool has_explicit_scheme(const QString& value) {
    static const QRegularExpression scheme_pattern(
        QStringLiteral(R"(^[A-Za-z][A-Za-z0-9+.-]*://)")
    );
    return scheme_pattern.match(value).hasMatch();
}

[[nodiscard]] bool looks_like_host(const QString& value) {
    static const QRegularExpression host_pattern(
        QStringLiteral(R"(^[A-Za-z0-9.-]+(?::[0-9]{1,5})?(?:/.*)?$)")
    );
    if (!host_pattern.match(value).hasMatch()) {
        return false;
    }

    const QString host = value.section(QLatin1Char('/'), 0, 0)
                             .section(QLatin1Char(':'), 0, 0)
                             .toLower();
    return host == QStringLiteral("localhost")
        || host.contains(QLatin1Char('.'));
}

} // namespace

AddressResolution resolve_address(const QString& raw_input) {
    const QString input = raw_input.trimmed();
    if (input.isEmpty()) {
        return invalid(QStringLiteral("Enter a web address or search terms."));
    }

    if (has_explicit_scheme(input)) {
        const QUrl url(input, QUrl::StrictMode);
        const QString scheme = url.scheme().toLower();
        if (scheme != QStringLiteral("http") && scheme != QStringLiteral("https")) {
            return invalid(QStringLiteral("Only HTTP and HTTPS addresses are supported."));
        }
        if (!url.isValid() || url.host().isEmpty()) {
            return invalid(QStringLiteral("The web address is not valid."));
        }
        return {AddressKind::Navigate, url, {}};
    }

    // Reject non-web schemes explicitly instead of silently passing them to
    // the embedded page engine (file:, javascript:, data:, ftp:, and similar).
    static const QRegularExpression scheme_like(
        QStringLiteral(R"(^[A-Za-z][A-Za-z0-9+.-]*:)")
    );
    const bool has_colon = input.contains(QLatin1Char(':'));
    const bool host_with_port = looks_like_host(input);
    if (has_colon && !host_with_port && scheme_like.match(input).hasMatch()) {
        return invalid(QStringLiteral("This address scheme is blocked."));
    }

    if (looks_like_host(input)) {
        const QString host = input.section(QLatin1Char('/'), 0, 0)
                                 .section(QLatin1Char(':'), 0, 0)
                                 .toLower();
        const QString scheme = host == QStringLiteral("localhost")
            || host == QStringLiteral("127.0.0.1")
            ? QStringLiteral("http://")
            : QStringLiteral("https://");
        const QUrl url(scheme + input, QUrl::StrictMode);
        if (!url.isValid() || url.host().isEmpty() || url.port(-1) > 65535) {
            return invalid(QStringLiteral("The web address is not valid."));
        }
        return {AddressKind::Navigate, url, {}};
    }

    return search_for(input);
}

} // namespace glassinecracks
