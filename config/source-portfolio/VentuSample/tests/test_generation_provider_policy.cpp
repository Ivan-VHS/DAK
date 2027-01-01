#include "generation_provider_policy.hpp"

#include <cstdlib>
#include <iostream>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}
}

int main() {
    using ventu::generation::Backend;
    using ventu::generation::Decision;
    using ventu::generation::Request;

    require(ventu::generation::allowed(Request{}),
            "local procedural generation must remain available");

    require(ventu::generation::evaluate(Request{Backend::RemoteModel, false, false}) ==
                Decision::RemoteBackendDisabled,
            "remote model generation must be disabled even when claimed free");
    require(ventu::generation::evaluate(Request{Backend::RemoteService, false, false}) ==
                Decision::RemoteBackendDisabled,
            "remote generation services must be disabled");
    require(ventu::generation::evaluate(Request{Backend::LocalProcedural, true, false}) ==
                Decision::CreditBillingDisabled,
            "any credit-consuming request must be rejected");
    require(ventu::generation::evaluate(Request{Backend::LocalProcedural, false, true}) ==
                Decision::NetworkAccessDisabled,
            "generation must not silently fall back to network access");
    require(!ventu::generation::allowed(Request{Backend::RemoteModel, true, true}),
            "remote and paid requests must fail closed");

    std::cout << "VentuSample generation provider policy tests passed.\n";
    return 0;
}
