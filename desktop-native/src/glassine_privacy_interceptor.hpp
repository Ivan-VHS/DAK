#pragma once

#include <QAtomicInteger>
#include <QWebEngineUrlRequestInterceptor>

class GlassinePrivacyInterceptor final : public QWebEngineUrlRequestInterceptor {
public:
    explicit GlassinePrivacyInterceptor(QObject *parent = nullptr);

    void setTrackingProtectionEnabled(bool enabled) noexcept;
    void setGlobalPrivacyControlEnabled(bool enabled) noexcept;
    int blockedRequestCount() const noexcept;

protected:
    void interceptRequest(QWebEngineUrlRequestInfo &info) override;

private:
    QAtomicInteger<int> trackingProtectionEnabled_{1};
    QAtomicInteger<int> globalPrivacyControlEnabled_{1};
    QAtomicInteger<int> blockedRequestCount_{0};
};
