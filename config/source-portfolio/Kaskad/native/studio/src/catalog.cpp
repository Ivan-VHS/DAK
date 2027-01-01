#include "kaskad_studio/studio_core.hpp"

#include <array>
#include <cstring>

namespace kaskad::studio {
namespace {

constexpr std::array<Repository, 8> kRepositories{{
    {"Kaskad", "Kaskad", "https://github.com/Ivan-VHS/Kaskad",
     "Primary mathematical corpus, K3 theory, claim registries, proof records and evidence.",
     BuildSystem::cmake, true},
    {"Reaper", "Reaper", "https://github.com/Ivan-VHS/Reaper",
     "Canonical .rpr language, reference runtime, native C17 subset, LSP/DAP and Studio tooling.",
     BuildSystem::cmake, true},
    {"Pytyliki", "Pytyliki", "https://github.com/Ivan-VHS/Pytyliki",
     "Independent C11 K3 bounded engine, schema/registry verification and research kernels.",
     BuildSystem::cmake, true},
    {"DAK", "DAK", "https://github.com/Ivan-VHS/DAK",
     "Host-side MORA desktop and operating-system/kernel engineering workspace.",
     BuildSystem::cmake, true},
    {"VentuSample", "VentuSample", "https://github.com/Ivan-VHS/VentuSample",
     "Qt/C++20 audio workstation and deterministic audio-generation modules.",
     BuildSystem::cmake, true},
    {"OPlague", "OPlague", "https://github.com/Ivan-VHS/OPlague",
     "Rust/Slint read-only hardware and driver-package inspection workspace.",
     BuildSystem::cargo, true},
    {"Ynifed", "Ynifed", "https://github.com/Ivan-VHS/Ynifed",
     "Native C11 decision system and validation utilities.",
     BuildSystem::cmake, true},
    {"MEMENTO", "MEMENTO", "https://github.com/Ivan-VHS/MEMENTO",
     "Native RIFT task, memo and alert records with a Qt desktop client.",
     BuildSystem::cmake, true}
}};

} // namespace

const Repository *repository_catalog(std::size_t *count) noexcept
{
    if (count != nullptr) *count = kRepositories.size();
    return kRepositories.data();
}

const Repository *repository_by_id(const std::string &id) noexcept
{
    for (const Repository &repository : kRepositories) {
        if (id == repository.id) return &repository;
    }
    return nullptr;
}

bool repository_catalog_valid() noexcept
{
    for (std::size_t left = 0u; left < kRepositories.size(); ++left) {
        const Repository &item = kRepositories[left];
        if (item.id == nullptr || item.id[0] == '\0' ||
            item.name == nullptr || item.name[0] == '\0' ||
            item.url == nullptr || std::strncmp(item.url, "https://github.com/", 19u) != 0 ||
            item.description == nullptr || item.description[0] == '\0') return false;
        for (std::size_t right = left + 1u; right < kRepositories.size(); ++right) {
            if (std::strcmp(item.id, kRepositories[right].id) == 0) return false;
        }
    }
    return true;
}

} // namespace kaskad::studio
