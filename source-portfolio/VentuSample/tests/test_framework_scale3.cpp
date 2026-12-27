#include "framework_scale3.hpp"

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}
}

int main() {
    using namespace ventu::framework_scale3;
    const std::vector<FrameworkContract> contracts{
        {"audio.core", "1.0.0", "dsp", {}, {"audio.buffer.v1"}, {}, {"audio.analysis"}, 1024u, 10u},
        {"audio.spatial", "1.2.0", "spatial", {"audio.core"}, {"audio.position.v1"},
         {"audio.buffer.v1"}, {"audio.analysis"}, 2048u, 20u},
        {"audio.report", "1.0.1", "evidence", {"audio.spatial"}, {"report.v1"},
         {"audio.position.v1"}, {"artifact.plan"}, 512u, 5u}
    };

    const auto plan = resolve(contracts, {"audio.report"});
    require(plan.valid(), "valid three-layer audio framework graph should resolve");
    require(plan.orderedIds == std::vector<std::string>({
        "audio.core", "audio.spatial", "audio.report"
    }), "dependencies should be resolved before consumers");
    require(plan.estimatedOutputBytes == 3584u, "output budget should be aggregated");
    require(plan.estimatedDurationMs == 35u, "duration budget should be aggregated");

    Policy tight;
    tight.maxOutputBytes = 100u;
    require(resolve(contracts, {"audio.report"}, tight).error ==
            Error::output_budget_exceeded, "output budget must be enforced");

    auto denied = contracts;
    denied[0].effects = {"device.write"};
    require(resolve(denied, {"audio.report"}).error == Error::denied_effect,
            "unapproved effects must be denied");

    auto cyclic = contracts;
    cyclic[0].dependencies = {"audio.report"};
    require(resolve(cyclic, {"audio.report"}).error == Error::dependency_cycle,
            "dependency cycles must be rejected");

    Health health;
    health.record(true, 9u);
    require(health.ready(), "successful first observation is ready");
    health.record(false, 30u, "output_limit");
    require(!health.ready(), "a failure blocks readiness");
    require(health.maxDurationMs == 30u && health.lastDiagnostic == "output_limit",
            "health evidence retains bounded diagnostic metrics");
    return 0;
}
