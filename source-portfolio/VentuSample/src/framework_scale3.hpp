#pragma once

#include <algorithm>
#include <cstdint>
#include <functional>
#include <limits>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace ventu::framework_scale3 {

struct FrameworkContract {
    std::string id;
    std::string version;
    std::string domain;
    std::vector<std::string> dependencies;
    std::vector<std::string> provides;
    std::vector<std::string> requirements;
    std::vector<std::string> effects{"audio.analysis", "artifact.plan"};
    std::uint64_t estimatedOutputBytes{0};
    std::uint64_t estimatedDurationMs{0};
};

enum class Error {
    none,
    invalid_contract,
    duplicate_id,
    missing_dependency,
    dependency_cycle,
    missing_capability,
    denied_effect,
    output_budget_exceeded,
    duration_budget_exceeded
};

struct Policy {
    std::uint64_t maxOutputBytes{512u * 1024u * 1024u};
    std::uint64_t maxDurationMs{120'000u};
    std::unordered_set<std::string> allowedEffects{
        "audio.analysis", "artifact.plan", "artifact.write"
    };
};

struct Plan {
    Error error{Error::none};
    std::vector<std::string> orderedIds;
    std::vector<std::string> availableCapabilities;
    std::uint64_t estimatedOutputBytes{0};
    std::uint64_t estimatedDurationMs{0};

    [[nodiscard]] bool valid() const noexcept { return error == Error::none; }
};

inline bool validToken(const std::string& value) {
    if (value.empty() || value.size() > 80u) return false;
    if (!((value.front() >= 'a' && value.front() <= 'z') ||
          (value.front() >= '0' && value.front() <= '9'))) return false;
    for (const unsigned char ch : value) {
        if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
              ch == '.' || ch == '-' || ch == '_')) return false;
    }
    return value.back() != '.' && value.back() != '-' && value.back() != '_';
}

inline bool validVersion(const std::string& value) {
    unsigned int components = 0u;
    std::size_t digits = 0u;
    if (value.empty()) return false;
    for (std::size_t i = 0u; i <= value.size(); ++i) {
        const char ch = i == value.size() ? '\0' : value[i];
        if (ch >= '0' && ch <= '9') {
            if (digits == 0u && ch == '0' && i + 1u < value.size() &&
                value[i + 1u] >= '0' && value[i + 1u] <= '9') return false;
            ++digits;
        } else if (ch == '.') {
            if (digits == 0u) return false;
            ++components;
            digits = 0u;
        } else if (ch == '\0') {
            if (digits == 0u) return false;
            ++components;
            break;
        } else {
            return false;
        }
    }
    return components == 3u;
}

inline Error validate(const std::vector<FrameworkContract>& contracts) {
    if (contracts.empty() || contracts.size() > 512u) return Error::invalid_contract;
    std::unordered_set<std::string> ids;
    for (const auto& item : contracts) {
        if (!validToken(item.id) || !validVersion(item.version) ||
            item.domain.empty()) return Error::invalid_contract;
        if (!ids.insert(item.id).second) return Error::duplicate_id;
        const auto validUnique = [](const std::vector<std::string>& values) {
            std::unordered_set<std::string> seen;
            for (const auto& value : values) {
                if (!validToken(value) || !seen.insert(value).second) return false;
            }
            return true;
        };
        if (!validUnique(item.dependencies) || !validUnique(item.provides) ||
            !validUnique(item.requirements) || !validUnique(item.effects)) {
            return Error::invalid_contract;
        }
    }
    for (const auto& item : contracts) {
        for (const auto& dependency : item.dependencies) {
            if (!ids.contains(dependency) || dependency == item.id) {
                return Error::missing_dependency;
            }
        }
    }
    return Error::none;
}

inline Plan resolve(
    const std::vector<FrameworkContract>& contracts,
    const std::vector<std::string>& selected,
    const Policy& policy = {},
    const std::vector<std::string>& initialCapabilities = {}
) {
    Plan plan;
    plan.error = validate(contracts);
    if (!plan.valid()) return plan;

    std::unordered_map<std::string, const FrameworkContract*> catalog;
    for (const auto& item : contracts) catalog.emplace(item.id, &item);
    std::unordered_set<std::string> closure;
    std::function<bool(const std::string&)> include = [&](const std::string& id) {
        const auto found = catalog.find(id);
        if (found == catalog.end()) {
            plan.error = Error::missing_dependency;
            return false;
        }
        if (!closure.insert(id).second) return true;
        for (const auto& dependency : found->second->dependencies) {
            if (!include(dependency)) return false;
        }
        return true;
    };
    for (const auto& id : selected) {
        if (!include(id)) return plan;
    }

    std::unordered_map<std::string, unsigned int> state;
    std::function<bool(const std::string&)> visit = [&](const std::string& id) {
        const unsigned int current = state[id];
        if (current == 1u) {
            plan.error = Error::dependency_cycle;
            return false;
        }
        if (current == 2u) return true;
        state[id] = 1u;
        for (const auto& dependency : catalog.at(id)->dependencies) {
            if (!visit(dependency)) return false;
        }
        state[id] = 2u;
        plan.orderedIds.push_back(id);
        return true;
    };
    for (const auto& item : contracts) {
        if (closure.contains(item.id) && !visit(item.id)) return plan;
    }

    std::unordered_set<std::string> available(
        initialCapabilities.begin(), initialCapabilities.end());
    std::unordered_set<std::string> effects;
    for (const auto& id : plan.orderedIds) {
        const auto& item = *catalog.at(id);
        for (const auto& capability : item.requirements) {
            if (!available.contains(capability)) {
                plan.error = Error::missing_capability;
                return plan;
            }
        }
        for (const auto& effect : item.effects) {
            if (!policy.allowedEffects.contains(effect)) {
                plan.error = Error::denied_effect;
                return plan;
            }
            effects.insert(effect);
        }
        if (item.estimatedOutputBytes >
            std::numeric_limits<std::uint64_t>::max() - plan.estimatedOutputBytes) {
            plan.error = Error::output_budget_exceeded;
            return plan;
        }
        if (item.estimatedDurationMs >
            std::numeric_limits<std::uint64_t>::max() - plan.estimatedDurationMs) {
            plan.error = Error::duration_budget_exceeded;
            return plan;
        }
        plan.estimatedOutputBytes += item.estimatedOutputBytes;
        plan.estimatedDurationMs += item.estimatedDurationMs;
        available.insert(item.provides.begin(), item.provides.end());
    }
    if (plan.estimatedOutputBytes > policy.maxOutputBytes) {
        plan.error = Error::output_budget_exceeded;
        return plan;
    }
    if (plan.estimatedDurationMs > policy.maxDurationMs) {
        plan.error = Error::duration_budget_exceeded;
        return plan;
    }
    plan.availableCapabilities.assign(available.begin(), available.end());
    std::sort(plan.availableCapabilities.begin(), plan.availableCapabilities.end());
    return plan;
}

struct Health {
    std::uint64_t invocations{0};
    std::uint64_t successes{0};
    std::uint64_t failures{0};
    std::uint64_t lastDurationMs{0};
    std::uint64_t maxDurationMs{0};
    std::string lastDiagnostic;

    void record(bool success, std::uint64_t durationMs, std::string diagnostic = {}) {
        if (invocations != std::numeric_limits<std::uint64_t>::max()) ++invocations;
        if (success) {
            if (successes != std::numeric_limits<std::uint64_t>::max()) ++successes;
            lastDiagnostic.clear();
        } else {
            if (failures != std::numeric_limits<std::uint64_t>::max()) ++failures;
            lastDiagnostic = diagnostic.empty() ? "unspecified_failure" : std::move(diagnostic);
        }
        lastDurationMs = durationMs;
        maxDurationMs = std::max(maxDurationMs, durationMs);
    }

    [[nodiscard]] bool ready() const noexcept {
        return invocations > 0u && successes > 0u && failures == 0u;
    }
};

} // namespace ventu::framework_scale3
