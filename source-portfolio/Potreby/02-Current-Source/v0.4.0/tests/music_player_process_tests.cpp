#include "music_player.hpp"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <unistd.h>

namespace {
bool wait_for_player(potreby::MusicPlayer& player)
{
    for (int attempt = 0; attempt < 50; ++attempt) {
        player.update();
        if (player.playing()) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return false;
}
} // namespace

int main(int argc, char** argv)
{
    if (argc != 2) {
        std::cerr << "usage: music-player-tests <fake-ffplay-path>\n";
        return 90;
    }

    const auto directory = std::filesystem::temp_directory_path() /
        ("potreby-music-player-" + std::to_string(static_cast<long long>(::getpid())));
    std::filesystem::create_directories(directory);
    for (const char* filename : {"first.mp3", "second.mp3"}) {
        std::ofstream stream(directory / filename, std::ios::binary);
        stream << "test-only placeholder";
    }

    (void)::setenv("POTREBY_FFPLAY", argv[1], 1);
    (void)::setenv("POTREBY_MUSIC_DIR", directory.c_str(), 1);

    int result = 0;
    {
        potreby::MusicPlayer player;
        player.set_track({"first.mp3", "FIRST"});
        if (!wait_for_player(player)) {
            std::cerr << "FAIL: first theme process did not start\n";
            result = 1;
        }

        if (result == 0) {
            player.set_paused(true);
            player.set_paused(false);
            player.set_enabled(false);
            if (player.playing()) {
                std::cerr << "FAIL: disabling music did not stop the player\n";
                result = 2;
            }
        }

        if (result == 0) {
            player.set_enabled(true);
            if (!wait_for_player(player)) {
                std::cerr << "FAIL: enabling music did not restart the player\n";
                result = 3;
            }
        }

        if (result == 0) {
            player.set_track({"second.mp3", "SECOND"});
            if (!wait_for_player(player) || player.track_title() != "SECOND") {
                std::cerr << "FAIL: switching themes did not start the new track\n";
                result = 4;
            }
        }

        player.stop();
        if (player.playing()) {
            std::cerr << "FAIL: stop left a child player running\n";
            result = 5;
        }
    }

    std::error_code error;
    std::filesystem::remove_all(directory, error);
    if (error) {
        std::cerr << "FAIL: could not remove temporary music test directory\n";
        return 6;
    }

    if (result == 0) {
        std::cout << "POTREBY MUSIC PLAYER PROCESS TESTS PASS\n";
    }
    return result;
}
