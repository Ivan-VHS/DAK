#include "daw_audio_device.hpp"
#include <QAudioFormat>
#include <QAudioSink>
#include <QAudioSource>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <optional>
#include <utility>

namespace ventu::daw {
namespace {
constexpr std::size_t kBlock = kMaxBlockFrames;
constexpr std::size_t kMaxFrameBytes = 8u;

std::optional<QAudioFormat> chooseFormat(const QAudioDevice& device, unsigned rate) {
    if (device.isNull() || rate < 8000u || rate > 192000u) return std::nullopt;
    for (int channels : {2, 1}) {
        for (auto sample : {QAudioFormat::Float, QAudioFormat::Int16}) {
            QAudioFormat format;
            format.setSampleRate(static_cast<int>(rate));
            format.setChannelCount(channels);
            format.setSampleFormat(sample);
            if (device.isFormatSupported(format)) return format;
        }
    }
    return std::nullopt;
}
std::size_t sampleBytes(const QAudioFormat& format) noexcept {
    if (format.sampleFormat() == QAudioFormat::Float) return sizeof(float);
    if (format.sampleFormat() == QAudioFormat::Int16) return sizeof(std::int16_t);
    return 0u;
}
float decode(const char* data, QAudioFormat::SampleFormat format) noexcept {
    if (format == QAudioFormat::Float) {
        float value = 0.0f;
        std::memcpy(&value, data, sizeof(value));
        return std::isfinite(value) ? value : 0.0f;
    }
    std::int16_t value = 0;
    std::memcpy(&value, data, sizeof(value));
    return static_cast<float>(value) / 32768.0f;
}
std::int16_t encode(float value) noexcept {
    value = std::clamp(std::isfinite(value) ? value : 0.0f, -1.0f, 1.0f);
    if (value <= -1.0f) return std::numeric_limits<std::int16_t>::min();
    return static_cast<std::int16_t>(std::lrint(value * 32767.0f));
}
qsizetype bufferSize(const QAudioFormat& format) noexcept {
    const auto bytes = format.bytesPerFrame();
    return bytes > 0 ? static_cast<qsizetype>(format.sampleRate() / 20) * bytes : 0;
}
} // namespace

class DawAudioDevice::OutputStream final : public QIODevice {
public:
    OutputStream(AudioEngine& engine, QAudioFormat format)
        : engine_(engine), format_(std::move(format)),
          channels_(static_cast<std::size_t>(format_.channelCount())),
          sampleBytes_(sampleBytes(format_)), frameBytes_(channels_ * sampleBytes_) {}
    bool openStream() { return frameBytes_ > 0u && frameBytes_ <= kMaxFrameBytes && open(QIODevice::ReadOnly); }
    bool isSequential() const override { return true; }
    qint64 bytesAvailable() const override {
        return QIODevice::bytesAvailable() + static_cast<qint64>(kBlock * frameBytes_);
    }
protected:
    qint64 readData(char* destination, qint64 maxSize) override {
        if (!destination || maxSize < 0) return -1;
        if (maxSize == 0) return 0;
        qint64 total = 0;
        while (total < maxSize) {
            if (pendingOffset_ >= pendingBytes_ && !render(maxSize - total)) break;
            const auto count = std::min(pendingBytes_ - pendingOffset_,
                                        static_cast<std::size_t>(maxSize - total));
            std::memcpy(destination + total, pending_.data() + pendingOffset_, count);
            pendingOffset_ += count;
            total += static_cast<qint64>(count);
        }
        return total;
    }
    qint64 writeData(const char*, qint64) override { return -1; }
private:
    bool render(qint64 wantedBytes) noexcept {
        if (frameBytes_ == 0u || wantedBytes <= 0) return false;
        const auto wanted = static_cast<std::size_t>(wantedBytes);
        const auto framesWanted = wanted / frameBytes_ + (wanted % frameBytes_ ? 1u : 0u);
        const auto frames = std::min(kBlock, std::max<std::size_t>(1u, framesWanted));
        std::fill_n(samples_.data(), frames * 2u, 0.0f);
        if (!engine_.renderBlock(samples_.data(), frames))
            std::fill_n(samples_.data(), frames * 2u, 0.0f);
        char* out = pending_.data();
        if (format_.sampleFormat() == QAudioFormat::Float) {
            if (channels_ == 2u) {
                std::memcpy(out, samples_.data(), frames * 2u * sizeof(float));
            } else {
                for (std::size_t f = 0; f < frames; ++f) {
                    const float mono = (samples_[f * 2u] + samples_[f * 2u + 1u]) * 0.5f;
                    std::memcpy(out + f * sampleBytes_, &mono, sizeof(mono));
                }
            }
        } else if (format_.sampleFormat() == QAudioFormat::Int16) {
            for (std::size_t f = 0; f < frames; ++f) {
                for (std::size_t ch = 0; ch < channels_; ++ch) {
                    const float sample = channels_ == 1u
                        ? (samples_[f * 2u] + samples_[f * 2u + 1u]) * 0.5f
                        : samples_[f * 2u + ch];
                    const auto value = encode(sample);
                    std::memcpy(out + (f * channels_ + ch) * sampleBytes_, &value, sizeof(value));
                }
            }
        } else return false;
        pendingOffset_ = 0u;
        pendingBytes_ = frames * frameBytes_;
        return true;
    }
    AudioEngine& engine_;
    QAudioFormat format_;
    std::size_t channels_{0u}, sampleBytes_{0u}, frameBytes_{0u};
    alignas(16) std::array<float, kBlock * 2u> samples_{};
    alignas(16) std::array<char, kBlock * kMaxFrameBytes> pending_{};
    std::size_t pendingOffset_{0u}, pendingBytes_{0u};
};

class DawAudioDevice::InputStream final : public QIODevice {
public:
    InputStream(AudioEngine& engine, QAudioFormat format)
        : engine_(engine), format_(std::move(format)),
          channels_(static_cast<std::size_t>(format_.channelCount())),
          sampleBytes_(sampleBytes(format_)), frameBytes_(channels_ * sampleBytes_) {}
    bool openStream() { return frameBytes_ > 0u && frameBytes_ <= kMaxFrameBytes && open(QIODevice::WriteOnly); }
    bool isSequential() const override { return true; }
protected:
    qint64 readData(char*, qint64) override { return -1; }
    qint64 writeData(const char* source, qint64 size) override {
        if (!source || size < 0) return -1;
        if (size == 0 || frameBytes_ == 0u) return 0;
        const auto bytes = static_cast<std::size_t>(size);
        std::size_t offset = 0u;
        if (remainderBytes_ != 0u) {
            const auto count = std::min(frameBytes_ - remainderBytes_, bytes);
            std::memcpy(remainder_.data() + remainderBytes_, source, count);
            remainderBytes_ += count;
            offset += count;
            if (remainderBytes_ == frameBytes_) {
                decodeFrames(remainder_.data(), 1u);
                remainderBytes_ = 0u;
            }
        }
        while (bytes - offset >= frameBytes_) {
            const auto frames = std::min(kBlock, (bytes - offset) / frameBytes_);
            decodeFrames(source + offset, frames);
            offset += frames * frameBytes_;
        }
        if (offset < bytes) {
            remainderBytes_ = bytes - offset;
            std::memcpy(remainder_.data(), source + offset, remainderBytes_);
        }
        return size;
    }
private:
    void decodeFrames(const char* data, std::size_t frames) noexcept {
        for (std::size_t f = 0; f < frames; ++f)
            for (std::size_t ch = 0; ch < channels_; ++ch)
                samples_[f * channels_ + ch] = decode(
                    data + f * frameBytes_ + ch * sampleBytes_, format_.sampleFormat());
        (void)engine_.captureInput(samples_.data(), frames, static_cast<unsigned>(channels_));
    }
    AudioEngine& engine_;
    QAudioFormat format_;
    std::size_t channels_{0u}, sampleBytes_{0u}, frameBytes_{0u};
    alignas(16) std::array<float, kBlock * 2u> samples_{};
    std::array<char, kMaxFrameBytes> remainder_{};
    std::size_t remainderBytes_{0u};
};

DawAudioDevice::DawAudioDevice(AudioEngine& engine) noexcept : engine_(engine) {}
DawAudioDevice::~DawAudioDevice() { stopAll(); }

bool DawAudioDevice::startOutput(const QAudioDevice& device, unsigned rate, std::string& error) {
    stopOutput();
    const auto format = chooseFormat(device, rate);
    if (!format) {
        error = "Output device does not support mono/stereo Float32 or Int16 at the session sample rate.";
        return false;
    }
    auto stream = std::make_unique<OutputStream>(engine_, *format);
    if (!stream->openStream()) { error = "Could not open the preallocated output stream."; return false; }
    auto sink = std::make_unique<QAudioSink>(device, *format);
    const auto bytes = bufferSize(*format);
    if (bytes > 0) sink->setBufferSize(bytes);
    sink->start(stream.get());
    if (sink->error() != QtAudio::NoError || sink->state() == QtAudio::StoppedState) {
        error = "Qt Multimedia could not start the selected audio output.";
        sink->stop();
        stream->close();
        return false;
    }
    outputStream_ = std::move(stream);
    sink_ = std::move(sink);
    error.clear();
    return true;
}

bool DawAudioDevice::startInput(const QAudioDevice& device, unsigned rate, std::string& error) {
    stopInput();
    const auto format = chooseFormat(device, rate);
    if (!format) {
        error = "Input device does not support mono/stereo Float32 or Int16 at the session sample rate.";
        return false;
    }
    auto stream = std::make_unique<InputStream>(engine_, *format);
    if (!stream->openStream()) { error = "Could not open the preallocated input stream."; return false; }
    auto source = std::make_unique<QAudioSource>(device, *format);
    const auto bytes = bufferSize(*format);
    if (bytes > 0) source->setBufferSize(bytes);
    source->start(stream.get());
    if (source->error() != QtAudio::NoError || source->state() == QtAudio::StoppedState) {
        error = "Qt Multimedia could not start the selected audio input.";
        source->stop();
        stream->close();
        return false;
    }
    inputStream_ = std::move(stream);
    source_ = std::move(source);
    error.clear();
    return true;
}

void DawAudioDevice::stopOutput() noexcept {
    if (sink_) sink_->stop();
    sink_.reset();
    if (outputStream_) outputStream_->close();
    outputStream_.reset();
}
void DawAudioDevice::stopInput() noexcept {
    if (source_) source_->stop();
    source_.reset();
    if (inputStream_) inputStream_->close();
    inputStream_.reset();
}
void DawAudioDevice::stopAll() noexcept { stopInput(); stopOutput(); }
bool DawAudioDevice::outputActive() const noexcept {
    return sink_ && sink_->state() != QtAudio::StoppedState;
}
bool DawAudioDevice::inputActive() const noexcept {
    return source_ && source_->state() != QtAudio::StoppedState;
}
} // namespace ventu::daw
