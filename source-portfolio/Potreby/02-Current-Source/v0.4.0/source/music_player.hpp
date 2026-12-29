#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <sys/types.h>

namespace potreby {

enum class MusicScreen {
    Title,
    Select,
    Plan,
    Fight,
    Result,
    Training,
    Gallery,
};

enum class MusicMode {
    Arcade,
    Versus,
    Training,
};

struct MusicTrack {
    std::string_view filename;
    std::string_view title;
};

MusicTrack choose_music_track(MusicScreen screen, MusicMode mode,
                              int arena_index, int story_stage) noexcept;

class MusicPlayer {
public:
    MusicPlayer() = default;
    ~MusicPlayer();

    MusicPlayer(const MusicPlayer&) = delete;
    MusicPlayer& operator=(const MusicPlayer&) = delete;

    void set_track(MusicTrack track);
    void set_enabled(bool enabled);
    void set_paused(bool paused);
    void set_volume(int volume);
    void update();
    void stop() noexcept;

    bool enabled() const noexcept { return enabled_; }
    bool playing() const noexcept { return child_pid_ > 0; }
    int volume() const noexcept { return volume_; }
    std::string_view track_title() const noexcept { return track_title_; }

private:
    std::filesystem::path resolve_track(std::string_view filename) const;
    void launch();
    void stop_process() noexcept;

    pid_t child_pid_ = -1;
    std::filesystem::path current_path_;
    std::string requested_filename_;
    std::string track_title_;
    int volume_ = 72;
    bool enabled_ = true;
    bool paused_ = false;
    bool failed_ = false;
};

} // namespace potreby
