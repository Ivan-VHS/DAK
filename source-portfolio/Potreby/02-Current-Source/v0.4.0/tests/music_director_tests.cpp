#include "music_player.hpp"

#include <array>
#include <iostream>
#include <string_view>

namespace {
bool expect(bool condition, std::string_view message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        return false;
    }
    return true;
}
} // namespace

int main()
{
    using namespace potreby;
    bool passed = true;

    constexpr std::array<MusicTrack, 9> arena_tracks{{
        {"Boss Stage Protocol (Remastered)(1).mp3", "BOSS STAGE PROTOCOL"},
        {"Slavic Raijin (Remastered).mp3", "SLAVIC RAIJIN"},
        {"SAMBO — Arcade Fighting Anthem (Remastered)(1).mp3", "SAMBO / ARCADE FIGHTING ANTHEM"},
        {"Boss Stage Protocol 2(1).mp3", "BOSS STAGE PROTOCOL 2"},
        {"Terminal Knockout (Remastered)(1).mp3", "TERMINAL KNOCKOUT"},
        {"Slavic Raijin (Remastered).mp3", "SLAVIC RAIJIN"},
        {"SAMBO — Arcade Fighting Anthem (Remastered)(1).mp3", "SAMBO / ARCADE FIGHTING ANTHEM"},
        {"Terminal Knockout (Remastered)(1).mp3", "TERMINAL KNOCKOUT"},
        {"Terminal Knockout 2 (Remastered) (1)(1).mp3", "TERMINAL KNOCKOUT 2"},
    }};

    passed &= expect(
        choose_music_track(MusicScreen::Title, MusicMode::Arcade, 0, 0).filename ==
            arena_tracks[2].filename,
        "main menu uses the arcade anthem");
    passed &= expect(
        choose_music_track(MusicScreen::Training, MusicMode::Training, 4, 0).filename ==
            arena_tracks[2].filename,
        "training dojo uses the arcade anthem");
    passed &= expect(
        choose_music_track(MusicScreen::Gallery, MusicMode::Versus, 8, 0).filename ==
            arena_tracks[2].filename,
        "fighter gallery uses the arcade anthem");

    for (int arena = 0; arena < static_cast<int>(arena_tracks.size()); ++arena) {
        const auto expected = arena_tracks[static_cast<std::size_t>(arena)];
        const auto selected = choose_music_track(
            MusicScreen::Select, MusicMode::Versus, arena, 0);
        passed &= expect(selected.filename == expected.filename,
                         "fighter select soundtrack matches its arena");
        const auto plan = choose_music_track(
            MusicScreen::Plan, MusicMode::Versus, arena, 0);
        const auto fight = choose_music_track(
            MusicScreen::Fight, MusicMode::Versus, arena, 0);
        const auto result = choose_music_track(
            MusicScreen::Result, MusicMode::Versus, arena, 0);
        passed &= expect(plan.filename == expected.filename &&
                         fight.filename == expected.filename &&
                         result.filename == expected.filename,
                         "planning, fight and result keep one arena theme");
    }

    passed &= expect(
        choose_music_track(MusicScreen::Fight, MusicMode::Arcade, 8, 8).filename ==
            arena_tracks[8].filename,
        "final story stage uses Terminal Knockout 2");
    passed &= expect(
        choose_music_track(MusicScreen::Fight, MusicMode::Arcade, 4, 4).filename ==
            arena_tracks[4].filename,
        "Underground Ring uses Terminal Knockout");

    if (!passed) {
        return 1;
    }
    std::cout << "POTREBY MUSIC DIRECTOR TESTS PASS\n";
    return 0;
}
