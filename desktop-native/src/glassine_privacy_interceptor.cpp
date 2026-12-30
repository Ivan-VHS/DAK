#include "glassine_privacy_interceptor.hpp"

#include <QSet>
#include <QUrl>
#include <QWebEngineUrlRequestInfo>

namespace {
bool sameSiteBoundary(const QString &left, const QString &right)
{
    if (left.isEmpty() || right.isEmpty())
        return false;
    return left == right
        || left.endsWith(QStringLiteral(".") + right)
        || right.endsWith(QStringLiteral(".") + left);
}

bool knownTracker(const QUrl &url)
{
    static const QSet<QString> blockedHosts{
        QStringLiteral("google-analytics.com"),
        QStringLiteral("www.google-analytics.com"),
        QStringLiteral("analytics.google.com"),
        QStringLiteral("googletagmanager.com"),
        QStringLiteral("www.googletagmanager.com"),
        QStringLiteral("doubleclick.net"),
        QStringLiteral("adservice.google.com"),
        QStringLiteral("googlesyndication.com"),
        QStringLiteral("pagead2.googlesyndication.com"),
        QStringLiteral("connect.facebook.net"),
        QStringLiteral("analytics.tiktok.com"),
        QStringLiteral("business-api.tiktok.com"),
        QStringLiteral("bat.bing.com"),
        QStringLiteral("clarity.ms"),
        QStringLiteral("www.clarity.ms"),
        QStringLiteral("hotjar.com"),
        QStringLiteral("static.hotjar.com"),
        QStringLiteral("script.hotjar.com"),
        QStringLiteral("segment.io"),
        QStringLiteral("api.segment.io"),
        QStringLiteral("cdn.segment.com"),
        QStringLiteral("mixpanel.com"),
        QStringLiteral("api.mixpanel.com"),
        QStringLiteral("scorecardresearch.com"),
        QStringLiteral("quantserve.com"),
        QStringLiteral("taboola.com"),
        QStringLiteral("trc.taboola.com"),
        QStringLiteral("outbrain.com"),
        QStringLiteral("widgets.outbrain.com"),
        QStringLiteral("criteo.com"),
        QStringLiteral("static.criteo.net"),
        QStringLiteral("ads-twitter.com"),
        QStringLiteral("analytics.twitter.com")
    };

    const QString host = url.host().toLower();
    for (const QString &candidate : blockedHosts) {
        if (host == candidate || host.endsWith(QLatin1Char('.') + candidate))
            return true;
    }

    // Facebook's main host serves essential first-party features too; only its
    // well-known tracking pixel path is filtered here.
    return (host == QStringLiteral("facebook.com")
            || host.endsWith(QStringLiteral(".facebook.com")))
        && url.path().startsWith(QStringLiteral("/tr"));
}
} // namespace

GlassinePrivacyInterceptor::GlassinePrivacyInterceptor(QObject *parent)
    : QWebEngineUrlRequestInterceptor(parent)
{
}

void GlassinePrivacyInterceptor::setTrackingProtectionEnabled(bool enabled) noexcept
{
    trackingProtectionEnabled_.storeRelaxed(enabled ? 1 : 0);
}

void GlassinePrivacyInterceptor::setGlobalPrivacyControlEnabled(bool enabled) noexcept
{
    globalPrivacyControlEnabled_.storeRelaxed(enabled ? 1 : 0);
}

int GlassinePrivacyInterceptor::blockedRequestCount() const noexcept
{
    return blockedRequestCount_.loadRelaxed();
}

void GlassinePrivacyInterceptor::interceptRequest(QWebEngineUrlRequestInfo &info)
{
    if (globalPrivacyControlEnabled_.loadRelaxed() != 0) {
        info.setHttpHeader(QByteArrayLiteral("Sec-GPC"), QByteArrayLiteral("1"));
    }

    if (trackingProtectionEnabled_.loadRelaxed() == 0)
        return;

    const QUrl requestUrl = info.requestUrl();
    if (!requestUrl.isValid() || !knownTracker(requestUrl))
        return;

    const QString requestHost = requestUrl.host().toLower();
    const QString firstPartyHost = info.firstPartyUrl().host().toLower();
    if (sameSiteBoundary(requestHost, firstPartyHost))
        return;

    info.block(true);
    blockedRequestCount_.fetchAndAddRelaxed(1);
}
