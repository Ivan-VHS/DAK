#include "../src/address_resolver.hpp"

#include <QCoreApplication>
#include <QUrlQuery>

#include <cassert>
#include <iostream>

using glassinecracks::AddressKind;
using glassinecracks::resolve_address;

int main(int argc, char* argv[]) {
    QCoreApplication application(argc, argv);

    const auto https = resolve_address(QStringLiteral("https://example.com/docs"));
    assert(https.kind == AddressKind::Navigate);
    assert(https.url.scheme() == QStringLiteral("https"));
    assert(https.url.host() == QStringLiteral("example.com"));

    const auto domain = resolve_address(QStringLiteral("example.com/path"));
    assert(domain.kind == AddressKind::Navigate);
    assert(domain.url.scheme() == QStringLiteral("https"));

    const auto localhost = resolve_address(QStringLiteral("localhost:8080/status"));
    assert(localhost.kind == AddressKind::Navigate);
    assert(localhost.url.scheme() == QStringLiteral("http"));
    assert(localhost.url.port() == 8080);

    const auto search = resolve_address(QStringLiteral("east coast sample workflow"));
    assert(search.kind == AddressKind::Search);
    assert(search.url.host() == QStringLiteral("duckduckgo.com"));
    assert(QUrlQuery(search.url).queryItemValue(QStringLiteral("q"))
           == QStringLiteral("east coast sample workflow"));

    const auto javascript = resolve_address(QStringLiteral("javascript:alert(1)"));
    assert(javascript.kind == AddressKind::Invalid);

    const auto file = resolve_address(QStringLiteral("file:///etc/passwd"));
    assert(file.kind == AddressKind::Invalid);

    const auto ftp = resolve_address(QStringLiteral("ftp://example.com/file"));
    assert(ftp.kind == AddressKind::Invalid);

    const auto data = resolve_address(QStringLiteral("data:text/html,<h1>blocked</h1>"));
    assert(data.kind == AddressKind::Invalid);

    const auto malformed_http = resolve_address(QStringLiteral("http://"));
    assert(malformed_http.kind == AddressKind::Invalid);

    const auto invalid_port = resolve_address(QStringLiteral("example.com:65536"));
    assert(invalid_port.kind == AddressKind::Invalid);

    const auto empty = resolve_address(QStringLiteral("   "));
    assert(empty.kind == AddressKind::Invalid);

    std::cout << "Glassinecracks address resolver: 11 assertions passed.\n";
    return 0;
}
