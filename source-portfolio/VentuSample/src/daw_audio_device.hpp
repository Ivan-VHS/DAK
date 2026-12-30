#pragma once
#include "daw_engine.hpp"
#include <QAudioDevice>
#include <QIODevice>
#include <memory>
#include <string>
class QAudioSink;
class QAudioSource;
namespace ventu::daw {
class DawAudioDevice final {
public:
    explicit DawAudioDevice(AudioEngine& engine) noexcept;
    ~DawAudioDevice();
    DawAudioDevice(const DawAudioDevice&) = delete;
    DawAudioDevice& operator=(const DawAudioDevice&) = delete;
    [[nodiscard]] bool startOutput(const QAudioDevice&, unsigned sampleRate, std::string& error);
    [[nodiscard]] bool startInput(const QAudioDevice&, unsigned sampleRate, std::string& error);
    void stopOutput() noexcept;
    void stopInput() noexcept;
    void stopAll() noexcept;
    [[nodiscard]] bool outputActive() const noexcept;
    [[nodiscard]] bool inputActive() const noexcept;
private:
    class OutputStream;
    class InputStream;
    AudioEngine& engine_;
    std::unique_ptr<OutputStream> outputStream_;
    std::unique_ptr<InputStream> inputStream_;
    std::unique_ptr<QAudioSink> sink_;
    std::unique_ptr<QAudioSource> source_;
};
} // namespace ventu::daw
