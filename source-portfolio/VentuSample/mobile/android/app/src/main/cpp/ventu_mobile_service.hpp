#pragma once

#include "generator.hpp"
#include <filesystem>
#include <cstdint>
#include <string>

namespace ventu::mobile {
inline constexpr std::uint32_t ContractVersion = 1;
inline constexpr std::uint64_t MaxWavBytes = 64ull * 1024ull * 1024ull;
inline constexpr int MobileSampleRate = 44100;

struct RenderReceipt {
    std::filesystem::path wavPath;
    std::uint64_t frames{};
    int sampleRate{};
    int seed{};
    int bpm{};
    int bars{};
    double peak{};
    double rms{};
};

bool renderOffline(const Parameters& request, const std::filesystem::path& output,
                   RenderReceipt& receipt, std::string& error);
} // namespace ventu::mobile
