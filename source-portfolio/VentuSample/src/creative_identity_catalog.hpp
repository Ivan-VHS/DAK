#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace ventu {

enum class CreativeIdentityGroup : std::uint8_t {
    Mogul,
    LuxuryMogul,
    LuxuryMogulIdentity,
    GodLevelModernDipsetAnthem,
    LuxeRawNycAnthem
};

struct CreativeIdentityEntry {
    std::string_view id;
    CreativeIdentityGroup group;
    std::string_view label;
};

inline constexpr std::size_t creativeIdentityGroupCount = 5;
inline constexpr std::size_t creativeIdentityEntriesPerGroup = 20;

inline constexpr std::array<CreativeIdentityEntry, 100> creativeIdentityCatalog{{
    {"mogul-01", CreativeIdentityGroup::Mogul, "Tycoon"},
    {"mogul-02", CreativeIdentityGroup::Mogul, "Magnate"},
    {"mogul-03", CreativeIdentityGroup::Mogul, "Business Baron"},
    {"mogul-04", CreativeIdentityGroup::Mogul, "Industrialist"},
    {"mogul-05", CreativeIdentityGroup::Mogul, "Business Titan"},
    {"mogul-06", CreativeIdentityGroup::Mogul, "Mogul King"},
    {"mogul-07", CreativeIdentityGroup::Mogul, "Corporate Magnate"},
    {"mogul-08", CreativeIdentityGroup::Mogul, "Empire Builder"},
    {"mogul-09", CreativeIdentityGroup::Mogul, "Power Broker"},
    {"mogul-10", CreativeIdentityGroup::Mogul, "Entrepreneur"},
    {"mogul-11", CreativeIdentityGroup::Mogul, "Financier"},
    {"mogul-12", CreativeIdentityGroup::Mogul, "Capitalist"},
    {"mogul-13", CreativeIdentityGroup::Mogul, "Media Tycoon"},
    {"mogul-14", CreativeIdentityGroup::Mogul, "Wealthy Investor"},
    {"mogul-15", CreativeIdentityGroup::Mogul, "Business Leader"},
    {"mogul-16", CreativeIdentityGroup::Mogul, "Industry Baron"},
    {"mogul-17", CreativeIdentityGroup::Mogul, "Corporate Titan"},
    {"mogul-18", CreativeIdentityGroup::Mogul, "Real Estate Magnate"},
    {"mogul-19", CreativeIdentityGroup::Mogul, "Market Leader"},
    {"mogul-20", CreativeIdentityGroup::Mogul, "Business Powerhouse"},
    {"luxury_mogul-01", CreativeIdentityGroup::LuxuryMogul, "Luxury Tycoon"},
    {"luxury_mogul-02", CreativeIdentityGroup::LuxuryMogul, "Luxury Magnate"},
    {"luxury_mogul-03", CreativeIdentityGroup::LuxuryMogul, "Opulent Mogul"},
    {"luxury_mogul-04", CreativeIdentityGroup::LuxuryMogul, "Elite Mogul"},
    {"luxury_mogul-05", CreativeIdentityGroup::LuxuryMogul, "Platinum Mogul"},
    {"luxury_mogul-06", CreativeIdentityGroup::LuxuryMogul, "Billionaire Mogul"},
    {"luxury_mogul-07", CreativeIdentityGroup::LuxuryMogul, "Prestige Tycoon"},
    {"luxury_mogul-08", CreativeIdentityGroup::LuxuryMogul, "Wealthy Magnate"},
    {"luxury_mogul-09", CreativeIdentityGroup::LuxuryMogul, "High-End Mogul"},
    {"luxury_mogul-10", CreativeIdentityGroup::LuxuryMogul, "Luxury Kingpin"},
    {"luxury_mogul-11", CreativeIdentityGroup::LuxuryMogul, "Millionaire Tycoon"},
    {"luxury_mogul-12", CreativeIdentityGroup::LuxuryMogul, "Royal Mogul"},
    {"luxury_mogul-13", CreativeIdentityGroup::LuxuryMogul, "Opulence Baron"},
    {"luxury_mogul-14", CreativeIdentityGroup::LuxuryMogul, "Elite Business Titan"},
    {"luxury_mogul-15", CreativeIdentityGroup::LuxuryMogul, "Luxury Empire Builder"},
    {"luxury_mogul-16", CreativeIdentityGroup::LuxuryMogul, "Platinum Tycoon"},
    {"luxury_mogul-17", CreativeIdentityGroup::LuxuryMogul, "Affluent Business Baron"},
    {"luxury_mogul-18", CreativeIdentityGroup::LuxuryMogul, "Prestige Mogul"},
    {"luxury_mogul-19", CreativeIdentityGroup::LuxuryMogul, "Ultra-Wealthy Tycoon"},
    {"luxury_mogul-20", CreativeIdentityGroup::LuxuryMogul, "Supreme Luxury Magnate"},
    {"luxury_mogul_identity-01", CreativeIdentityGroup::LuxuryMogulIdentity, "Luxury Mogul Persona"},
    {"luxury_mogul_identity-02", CreativeIdentityGroup::LuxuryMogulIdentity, "Elite Tycoon Identity"},
    {"luxury_mogul_identity-03", CreativeIdentityGroup::LuxuryMogulIdentity, "Opulent Business Identity"},
    {"luxury_mogul_identity-04", CreativeIdentityGroup::LuxuryMogulIdentity, "Platinum Mogul Persona"},
    {"luxury_mogul_identity-05", CreativeIdentityGroup::LuxuryMogulIdentity, "Luxury Magnate Image"},
    {"luxury_mogul_identity-06", CreativeIdentityGroup::LuxuryMogulIdentity, "Billionaire Mogul Identity"},
    {"luxury_mogul_identity-07", CreativeIdentityGroup::LuxuryMogulIdentity, "Prestige Tycoon Persona"},
    {"luxury_mogul_identity-08", CreativeIdentityGroup::LuxuryMogulIdentity, "Royal Mogul Presence"},
    {"luxury_mogul_identity-09", CreativeIdentityGroup::LuxuryMogulIdentity, "Elite Empire Identity"},
    {"luxury_mogul_identity-10", CreativeIdentityGroup::LuxuryMogulIdentity, "Affluent Mogul Aesthetic"},
    {"luxury_mogul_identity-11", CreativeIdentityGroup::LuxuryMogulIdentity, "Luxury Kingpin Persona"},
    {"luxury_mogul_identity-12", CreativeIdentityGroup::LuxuryMogulIdentity, "Supreme Tycoon Identity"},
    {"luxury_mogul_identity-13", CreativeIdentityGroup::LuxuryMogulIdentity, "Millionaire Boss Persona"},
    {"luxury_mogul_identity-14", CreativeIdentityGroup::LuxuryMogulIdentity, "Opulent Magnate Presence"},
    {"luxury_mogul_identity-15", CreativeIdentityGroup::LuxuryMogulIdentity, "Platinum Executive Identity"},
    {"luxury_mogul_identity-16", CreativeIdentityGroup::LuxuryMogulIdentity, "High-End Mogul Image"},
    {"luxury_mogul_identity-17", CreativeIdentityGroup::LuxuryMogulIdentity, "Luxury Dynasty Persona"},
    {"luxury_mogul_identity-18", CreativeIdentityGroup::LuxuryMogulIdentity, "Prestigious Mogul Identity"},
    {"luxury_mogul_identity-19", CreativeIdentityGroup::LuxuryMogulIdentity, "Ultra-Elite Tycoon Presence"},
    {"luxury_mogul_identity-20", CreativeIdentityGroup::LuxuryMogulIdentity, "Iconic Luxury Boss Identity"},
    {"god_level_modern_dipset_anthem-01", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "God-Tier Modern Dipset Anthem"},
    {"god_level_modern_dipset_anthem-02", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Legendary Neo-Dipset Masterpiece"},
    {"god_level_modern_dipset_anthem-03", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Supreme Diplomat-Era Revival"},
    {"god_level_modern_dipset_anthem-04", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Ultimate Modern Dipset Banger"},
    {"god_level_modern_dipset_anthem-05", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Elite East Coast Hip-Hop Anthem"},
    {"god_level_modern_dipset_anthem-06", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Iconic Diplomat Dynasty Sound"},
    {"god_level_modern_dipset_anthem-07", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Platinum Neo-Dipset Classic"},
    {"god_level_modern_dipset_anthem-08", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Unrivaled Harlem Hip-Hop Anthem"},
    {"god_level_modern_dipset_anthem-09", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Divine Modern Dipset Energy"},
    {"god_level_modern_dipset_anthem-10", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Royal Diplomat Street Anthem"},
    {"god_level_modern_dipset_anthem-11", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Next-Level Dipset Masterpiece"},
    {"god_level_modern_dipset_anthem-12", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Mythic East Coast Rap Anthem"},
    {"god_level_modern_dipset_anthem-13", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Monumental Neo-Dipset Revival"},
    {"god_level_modern_dipset_anthem-14", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Apex-Level Diplomat Sound"},
    {"god_level_modern_dipset_anthem-15", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Transcendent Modern Dipset Vibe"},
    {"god_level_modern_dipset_anthem-16", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Godlike Harlem Rap Anthem"},
    {"god_level_modern_dipset_anthem-17", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Supreme Street Royalty Sound"},
    {"god_level_modern_dipset_anthem-18", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Legendary Dipset Renaissance"},
    {"god_level_modern_dipset_anthem-19", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Unstoppable Diplomat Hip-Hop Banger"},
    {"god_level_modern_dipset_anthem-20", CreativeIdentityGroup::GodLevelModernDipsetAnthem, "Ultimate Neo-Dipset Dynasty Anthem"},
    {"luxe_raw_nyc_anthem-01", CreativeIdentityGroup::LuxeRawNycAnthem, "Luxe Raw New York Anthem"},
    {"luxe_raw_nyc_anthem-02", CreativeIdentityGroup::LuxeRawNycAnthem, "Luxury NYC Street Anthem"},
    {"luxe_raw_nyc_anthem-03", CreativeIdentityGroup::LuxeRawNycAnthem, "Platinum Raw NYC Sound"},
    {"luxe_raw_nyc_anthem-04", CreativeIdentityGroup::LuxeRawNycAnthem, "Elite New York Street Anthem"},
    {"luxe_raw_nyc_anthem-05", CreativeIdentityGroup::LuxeRawNycAnthem, "Opulent NYC Hip-Hop Anthem"},
    {"luxe_raw_nyc_anthem-06", CreativeIdentityGroup::LuxeRawNycAnthem, "Gritty Luxury Rap Anthem"},
    {"luxe_raw_nyc_anthem-07", CreativeIdentityGroup::LuxeRawNycAnthem, "Royal NYC Street Sound"},
    {"luxe_raw_nyc_anthem-08", CreativeIdentityGroup::LuxeRawNycAnthem, "Premium East Coast Anthem"},
    {"luxe_raw_nyc_anthem-09", CreativeIdentityGroup::LuxeRawNycAnthem, "High-End New York Rap"},
    {"luxe_raw_nyc_anthem-10", CreativeIdentityGroup::LuxeRawNycAnthem, "Raw Platinum Hip-Hop"},
    {"luxe_raw_nyc_anthem-11", CreativeIdentityGroup::LuxeRawNycAnthem, "Luxury Street Rap Anthem"},
    {"luxe_raw_nyc_anthem-12", CreativeIdentityGroup::LuxeRawNycAnthem, "Supreme NYC Hustler Anthem"},
    {"luxe_raw_nyc_anthem-13", CreativeIdentityGroup::LuxeRawNycAnthem, "Golden Era Luxury Rap"},
    {"luxe_raw_nyc_anthem-14", CreativeIdentityGroup::LuxeRawNycAnthem, "Iconic New York Street Sound"},
    {"luxe_raw_nyc_anthem-15", CreativeIdentityGroup::LuxeRawNycAnthem, "Grimy Platinum Rap Anthem"},
    {"luxe_raw_nyc_anthem-16", CreativeIdentityGroup::LuxeRawNycAnthem, "Prestige NYC Hip-Hop"},
    {"luxe_raw_nyc_anthem-17", CreativeIdentityGroup::LuxeRawNycAnthem, "Opulent East Coast Banger"},
    {"luxe_raw_nyc_anthem-18", CreativeIdentityGroup::LuxeRawNycAnthem, "Cinematic Luxury Street Rap"},
    {"luxe_raw_nyc_anthem-19", CreativeIdentityGroup::LuxeRawNycAnthem, "Millionaire NYC Anthem"},
    {"luxe_raw_nyc_anthem-20", CreativeIdentityGroup::LuxeRawNycAnthem, "God-Tier Raw New York Sound"}
}};

constexpr std::span<const CreativeIdentityEntry> creativeIdentityEntriesFor(
    CreativeIdentityGroup group) noexcept
{
    const auto index = static_cast<std::size_t>(group);
    if (index >= creativeIdentityGroupCount) return {};
    const auto offset = index * creativeIdentityEntriesPerGroup;
    return {creativeIdentityCatalog.data() + offset, creativeIdentityEntriesPerGroup};
}

constexpr bool creativeIdentityCatalogIsValid() noexcept
{
    if (creativeIdentityCatalog.size() !=
        creativeIdentityGroupCount * creativeIdentityEntriesPerGroup) {
        return false;
    }

    for (std::size_t index = 0; index < creativeIdentityCatalog.size(); ++index) {
        const auto& entry = creativeIdentityCatalog[index];
        const auto expectedGroup = index / creativeIdentityEntriesPerGroup;
        if (entry.id.empty() || entry.label.empty() ||
            static_cast<std::size_t>(entry.group) != expectedGroup) {
            return false;
        }

        for (std::size_t other = index + 1; other < creativeIdentityCatalog.size(); ++other) {
            if (entry.id == creativeIdentityCatalog[other].id) return false;
        }
    }
    return true;
}

static_assert(creativeIdentityCatalogIsValid());

} // namespace ventu
