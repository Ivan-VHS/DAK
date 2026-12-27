#pragma once

namespace ventu::generation {

enum class Backend {
    LocalProcedural,
    RemoteModel,
    RemoteService
};

enum class Decision {
    Allowed,
    RemoteBackendDisabled,
    CreditBillingDisabled,
    NetworkAccessDisabled
};

struct Request {
    Backend backend{Backend::LocalProcedural};
    bool consumesCredits{false};
    bool requiresNetwork{false};
};

// This is a code-level safety boundary, not a UI preference. Remote providers
// remain unavailable even when a provider advertises a free tier: availability,
// pricing and credit requirements can change outside the application.
constexpr Decision evaluate(const Request& request) noexcept {
    if (request.backend != Backend::LocalProcedural)
        return Decision::RemoteBackendDisabled;
    if (request.consumesCredits)
        return Decision::CreditBillingDisabled;
    if (request.requiresNetwork)
        return Decision::NetworkAccessDisabled;
    return Decision::Allowed;
}

constexpr bool allowed(const Request& request) noexcept {
    return evaluate(request) == Decision::Allowed;
}

} // namespace ventu::generation
