#pragma once

#include <cstdint>
#include <memory>

class CrownFourAudio final {
public:
    enum class Cue : std::uint8_t { Move = 1U, Check = 2U, Mate = 3U, Error = 4U };

    CrownFourAudio();
    ~CrownFourAudio();

    CrownFourAudio(const CrownFourAudio &) = delete;
    CrownFourAudio &operator=(const CrownFourAudio &) = delete;

    [[nodiscard]] bool start();
    void stop() noexcept;
    void setEnabled(bool enabled) noexcept;
    [[nodiscard]] bool enabled() const noexcept;
    [[nodiscard]] bool available() const noexcept;
    void cue(Cue cue) noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
