#include "music_player.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <signal.h>

namespace potreby {
namespace {

constexpr MusicTrack kSambo{
    "SAMBO — Arcade Fighting Anthem (Remastered)(1).mp3",
    "SAMBO / ARCADE FIGHTING ANTHEM"
};
constexpr MusicTrack kSlavicRaijin{
    "Slavic Raijin (Remastered).mp3",
    "SLAVIC RAIJIN"
};
constexpr MusicTrack kBossStageProtocol{
    "Boss Stage Protocol (Remastered)(1).mp3",
    "BOSS STAGE PROTOCOL"
};
constexpr MusicTrack kBossStageProtocolTwo{
    "Boss Stage Protocol 2(1).mp3",
    "BOSS STAGE PROTOCOL 2"
};
constexpr MusicTrack kTerminalKnockout{
    "Terminal Knockout (Remastered)(1).mp3",
    "TERMINAL KNOCKOUT"
};
constexpr MusicTrack kTerminalKnockoutTwo{
    "Terminal Knockout 2 (Remastered) (1)(1).mp3",
    "TERMINAL KNOCKOUT 2"
};

MusicTrack arena_track(int arena_index) noexcept
{
    switch (arena_index) {
    case 0: return kBossStageProtocol;       // Factory Yard
    case 1: return kSlavicRaijin;            // Night Bridge
    case 2: return kSambo;                   // Arcade Hall
    case 3: return kBossStageProtocolTwo;    // Harbor Crane
    case 4: return kTerminalKnockout;        // Underground Ring
    case 5: return kSlavicRaijin;            // Tower Rooftop
    case 6: return kSambo;                   // Neon Dock
    case 7: return kTerminalKnockout;       // 16-Bit Rooftop
    case 8: return kTerminalKnockoutTwo;     // Metro Depot / final stage
    default: return kSambo;
    }
}

const char* environment_value(const char* name) noexcept
{
    const char* value = std::getenv(name);
    return value != nullptr && value[0] != '\0' ? value : nullptr;
}

bool is_regular_file_path(const std::filesystem::path& path) noexcept
{
    std::error_code error;
    return std::filesystem::is_regular_file(path, error) && !error;
}

} // namespace

MusicTrack choose_music_track(MusicScreen screen, MusicMode mode,
                              int arena_index, int story_stage) noexcept
{
    switch (screen) {
    case MusicScreen::Title:
    case MusicScreen::Training:
    case MusicScreen::Gallery:
        return kSambo;
    case MusicScreen::Select:
    case MusicScreen::Plan:
        return arena_track(arena_index);
    case MusicScreen::Fight:
    case MusicScreen::Result:
        if (mode == MusicMode::Arcade && story_stage >= 8) {
            return kTerminalKnockoutTwo;
        }
        return arena_track(arena_index);
    }
    return kSambo;
}

MusicPlayer::~MusicPlayer()
{
    stop();
}

std::filesystem::path MusicPlayer::resolve_track(std::string_view filename) const
{
    const std::filesystem::path relative{std::string(filename)};
    if (const char* override_directory = environment_value("POTREBY_MUSIC_DIR")) {
        const auto candidate = std::filesystem::path(override_directory) / relative;
        if (is_regular_file_path(candidate)) {
            return candidate;
        }
    }

#ifdef POTREBY_AUDIO_ASSET_DIR
    {
        const auto candidate = std::filesystem::path(POTREBY_AUDIO_ASSET_DIR) / relative;
        if (is_regular_file_path(candidate)) {
            return candidate;
        }
    }
#endif

#ifdef POTREBY_INSTALL_AUDIO_DIR
    {
        const auto candidate = std::filesystem::path(POTREBY_INSTALL_AUDIO_DIR) / relative;
        if (is_regular_file_path(candidate)) {
            return candidate;
        }
    }
#endif

    if (const char* xdg_data_home = environment_value("XDG_DATA_HOME")) {
        const auto candidate = std::filesystem::path(xdg_data_home) /
                               "potreby" / "audio" / relative;
        if (is_regular_file_path(candidate)) {
            return candidate;
        }
    }
    if (const char* home = environment_value("HOME")) {
        const auto candidate = std::filesystem::path(home) /
                               ".local" / "share" / "potreby" / "audio" / relative;
        if (is_regular_file_path(candidate)) {
            return candidate;
        }
    }

    const std::filesystem::path candidates[] = {
        std::filesystem::path("Audio") / "MP3" / relative,
        std::filesystem::path("share") / "potreby" / "audio" / relative,
        std::filesystem::path("/usr/local/share/potreby/audio") / relative,
        std::filesystem::path("/usr/share/potreby/audio") / relative,
    };
    for (const auto& candidate : candidates) {
        if (is_regular_file_path(candidate)) {
            return candidate;
        }
    }
    return {};
}

void MusicPlayer::set_track(MusicTrack track)
{
    const std::string filename(track.filename);
    if (filename == requested_filename_) {
        return;
    }

    stop_process();
    requested_filename_ = filename;
    track_title_ = std::string(track.title);
    current_path_.clear();
    failed_ = false;
    paused_ = false;

    if (enabled_) {
        launch();
    }
}

void MusicPlayer::set_enabled(bool enabled)
{
    if (enabled_ == enabled) {
        return;
    }
    enabled_ = enabled;
    if (!enabled_) {
        stop_process();
        return;
    }

    failed_ = false;
    launch();
}

void MusicPlayer::set_paused(bool paused)
{
    if (paused_ == paused) {
        return;
    }
    paused_ = paused;
    if (child_pid_ > 0) {
        (void)::kill(child_pid_, paused_ ? SIGSTOP : SIGCONT);
    } else if (!paused_ && enabled_ && !requested_filename_.empty() && !failed_) {
        launch();
    }
}

void MusicPlayer::set_volume(int volume)
{
    const int next = std::clamp(volume, 0, 100);
    if (volume_ == next) {
        return;
    }
    volume_ = next;
    if (child_pid_ > 0) {
        stop_process();
        if (enabled_) {
            launch();
        }
    }
}

void MusicPlayer::update()
{
    if (child_pid_ <= 0) {
        return;
    }

    int status = 0;
    const pid_t result = ::waitpid(child_pid_, &status, WNOHANG);
    if (result == 0 || (result < 0 && errno == EINTR)) {
        return;
    }
    if (result < 0) {
        child_pid_ = -1;
        failed_ = true;
        std::fprintf(stderr, "POTREBY music: waitpid failed; music playback stopped.\n");
        return;
    }

    child_pid_ = -1;
    if (WIFEXITED(status) && WEXITSTATUS(status) == 0 &&
        enabled_ && !paused_ && !requested_filename_.empty()) {
        launch(); // Restart cleanly at end-of-file; no second player overlaps.
        return;
    }

    failed_ = true;
    if (WIFEXITED(status) && WEXITSTATUS(status) == 127) {
        std::fprintf(stderr,
                     "POTREBY music: ffplay was not found. Install FFmpeg or set POTREBY_FFPLAY.\n");
    } else if (WIFEXITED(status) && WEXITSTATUS(status) != 0) {
        std::fprintf(stderr,
                     "POTREBY music: ffplay could not play '%s' (exit %d).\n",
                     requested_filename_.c_str(), WEXITSTATUS(status));
    }
}

void MusicPlayer::launch()
{
    if (!enabled_ || paused_ || failed_ || child_pid_ > 0 ||
        requested_filename_.empty()) {
        return;
    }

    current_path_ = resolve_track(requested_filename_);
    if (current_path_.empty()) {
        failed_ = true;
        std::fprintf(stderr,
                     "POTREBY music: theme file '%s' is missing; set POTREBY_MUSIC_DIR.\n",
                     requested_filename_.c_str());
        return;
    }

    const std::string volume_argument = std::to_string(volume_);
    const char* executable = environment_value("POTREBY_FFPLAY");
#ifdef POTREBY_FFPLAY_DEFAULT
    if (executable == nullptr) {
        executable = POTREBY_FFPLAY_DEFAULT;
    }
#endif
    if (executable == nullptr) {
        executable = "ffplay";
    }

    const pid_t child = ::fork();
    if (child < 0) {
        failed_ = true;
        std::fprintf(stderr, "POTREBY music: cannot start ffplay (fork failed).\n");
        return;
    }
    if (child == 0) {
        const int null_descriptor = ::open("/dev/null", O_WRONLY);
        if (null_descriptor >= 0) {
            (void)::dup2(null_descriptor, STDOUT_FILENO);
            (void)::dup2(null_descriptor, STDERR_FILENO);
            if (null_descriptor > STDERR_FILENO) {
                (void)::close(null_descriptor);
            }
        }
        ::execlp(executable, executable,
                 "-nodisp", "-autoexit", "-loglevel", "error",
                 "-volume", volume_argument.c_str(),
                 current_path_.c_str(), static_cast<char*>(nullptr));
        ::_exit(errno == ENOENT ? 127 : 126);
    }

    child_pid_ = child;
}

void MusicPlayer::stop_process() noexcept
{
    if (child_pid_ <= 0) {
        return;
    }

    const pid_t child = child_pid_;
    child_pid_ = -1;
    (void)::kill(child, SIGCONT);
    (void)::kill(child, SIGTERM);

    int status = 0;
    for (int attempt = 0; attempt < 40; ++attempt) {
        const pid_t result = ::waitpid(child, &status, WNOHANG);
        if (result == child || (result < 0 && errno == ECHILD)) {
            return;
        }
        if (result < 0 && errno != EINTR) {
            return;
        }
        ::usleep(10000);
    }

    (void)::kill(child, SIGKILL);
    while (::waitpid(child, &status, 0) < 0 && errno == EINTR) {
    }
}

void MusicPlayer::stop() noexcept
{
    stop_process();
    requested_filename_.clear();
    track_title_.clear();
    current_path_.clear();
}

} // namespace potreby
