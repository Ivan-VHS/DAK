#include "crown_four_audio.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <memory>

#ifdef DAK_HAS_QT_MULTIMEDIA
#include <QAudioDevice>
#include <QAudioFormat>
#include <QAudioSink>
#include <QIODevice>
#include <QMediaDevices>

#include <limits>

namespace {
constexpr std::uint32_t kSampleRate = 22050U;
constexpr std::uint32_t kTempo = 112U;
constexpr std::uint32_t kStepFrames = (kSampleRate * 60U) / (kTempo * 4U);
constexpr std::array<std::uint16_t, 16U> kMelodyHz{{
    330U, 392U, 494U, 392U, 523U, 494U, 392U, 330U,
    330U, 392U, 587U, 494U, 523U, 659U, 587U, 494U
}};
constexpr std::array<std::uint16_t, 4U> kBassHz{{82U, 82U, 65U, 73U}};

std::uint32_t phaseStep(std::uint32_t frequency) noexcept
{
    return frequency == 0U ? 0U
        : static_cast<std::uint32_t>((static_cast<std::uint64_t>(frequency) << 32U) / kSampleRate);
}

class ChiptuneStream final : public QIODevice {
public:
    explicit ChiptuneStream(std::atomic<bool> &enabled, std::atomic<std::uint8_t> &pendingCue)
        : enabled_(enabled), pendingCue_(pendingCue)
    {
        setOpenMode(QIODevice::ReadOnly);
    }

    bool isSequential() const override { return true; }

    qint64 bytesAvailable() const override
    {
        // The stream synthesizes samples on demand; advertise a bounded rolling
        // window so QAudioSink does not mistake the live source for an empty file.
        return static_cast<qint64>(kSampleRate) * static_cast<qint64>(sizeof(std::int16_t))
            + QIODevice::bytesAvailable();
    }

protected:
    qint64 readData(char *data, qint64 maximumSize) override
    {
        if (data == nullptr || maximumSize <= 0) return 0;
        const qint64 samples = maximumSize / static_cast<qint64>(sizeof(std::int16_t));
        const std::uint8_t requestedCue = pendingCue_.exchange(0U, std::memory_order_acq_rel);
        if (requestedCue != 0U) {
            cueKind_ = requestedCue;
            cueFrames_ = kSampleRate / 9U;
            cuePhase_ = 0U;
        }

        for (qint64 index = 0; index < samples; ++index) {
            std::int32_t mixed = 0;
            if (enabled_.load(std::memory_order_relaxed)) {
                const std::uint64_t step = (frame_ / kStepFrames) % 64U;
                const std::uint32_t bar = static_cast<std::uint32_t>(step / 16U);
                const std::uint32_t beatStep = static_cast<std::uint32_t>(step % 16U);
                const std::uint16_t melody = kMelodyHz[beatStep];
                const std::uint16_t bass = (beatStep % 4U == 0U) ? kBassHz[bar % 4U] : 0U;

                melodyPhase_ += phaseStep(melody);
                bassPhase_ += phaseStep(bass);
                const std::int32_t lead = melody == 0U ? 0
                    : ((melodyPhase_ & 0x80000000U) != 0U ? 1 : -1) * 1900;
                const std::int32_t low = bass == 0U ? 0
                    : ((bassPhase_ & 0x80000000U) != 0U ? 1 : -1) * 1250;
                mixed += lead + low;
            }

            if (cueFrames_ > 0U && enabled_.load(std::memory_order_relaxed)) {
                const std::uint32_t frequency = cueKind_ == 2U ? 988U
                    : cueKind_ == 3U ? (cueFrames_ > kSampleRate / 18U ? 784U : 1047U)
                    : cueKind_ == 4U ? 165U : 740U;
                cuePhase_ += phaseStep(frequency);
                mixed += (cuePhase_ & 0x80000000U) != 0U ? 1800 : -1800;
                --cueFrames_;
            } else {
                cueFrames_ = 0U;
            }

            const std::int16_t sample = static_cast<std::int16_t>(std::clamp(mixed, -7000, 7000));
            const auto byteOffset = static_cast<std::size_t>(index)
                * sizeof(std::int16_t);
            std::memcpy(data + byteOffset, &sample, sizeof(sample));
            ++frame_;
        }
        return samples * static_cast<qint64>(sizeof(std::int16_t));
    }

    qint64 writeData(const char *, qint64) override { return -1; }

private:
    std::atomic<bool> &enabled_;
    std::atomic<std::uint8_t> &pendingCue_;
    std::uint64_t frame_ = 0U;
    std::uint32_t melodyPhase_ = 0U;
    std::uint32_t bassPhase_ = 0U;
    std::uint32_t cuePhase_ = 0U;
    std::uint32_t cueFrames_ = 0U;
    std::uint8_t cueKind_ = 0U;
};
} // namespace
#endif

struct CrownFourAudio::Impl final {
    std::atomic<bool> enabled{true};
    std::atomic<std::uint8_t> pendingCue{0U};
    bool ready = false;
#ifdef DAK_HAS_QT_MULTIMEDIA
    std::unique_ptr<ChiptuneStream> stream;
    std::unique_ptr<QAudioSink> sink;
#endif
};

CrownFourAudio::CrownFourAudio() : impl_(std::make_unique<Impl>()) {}
CrownFourAudio::~CrownFourAudio() { stop(); }

bool CrownFourAudio::start()
{
#ifdef DAK_HAS_QT_MULTIMEDIA
    if (impl_->ready) return true;
    const QAudioDevice device = QMediaDevices::defaultAudioOutput();
    if (device.isNull()) return false;

    QAudioFormat format;
    format.setSampleRate(static_cast<int>(kSampleRate));
    format.setChannelCount(1);
    format.setSampleFormat(QAudioFormat::Int16);
    if (!device.isFormatSupported(format)) return false;

    impl_->stream = std::make_unique<ChiptuneStream>(impl_->enabled, impl_->pendingCue);
    impl_->sink = std::make_unique<QAudioSink>(device, format);
    impl_->sink->setVolume(0.22);
    impl_->sink->start(impl_->stream.get());
    impl_->ready = impl_->sink->state() == QtAudio::ActiveState;
    return impl_->ready;
#else
    return false;
#endif
}

void CrownFourAudio::stop() noexcept
{
#ifdef DAK_HAS_QT_MULTIMEDIA
    if (impl_->sink) impl_->sink->stop();
    impl_->sink.reset();
    if (impl_->stream) impl_->stream->close();
    impl_->stream.reset();
#endif
    impl_->ready = false;
}

void CrownFourAudio::setEnabled(bool enabled) noexcept
{
    impl_->enabled.store(enabled, std::memory_order_release);
    if (!enabled) impl_->pendingCue.store(0U, std::memory_order_release);
}

bool CrownFourAudio::enabled() const noexcept
{
    return impl_->enabled.load(std::memory_order_acquire);
}

bool CrownFourAudio::available() const noexcept
{
    return impl_->ready;
}

void CrownFourAudio::cue(Cue cueValue) noexcept
{
    if (!impl_->enabled.load(std::memory_order_acquire)) return;
    impl_->pendingCue.store(static_cast<std::uint8_t>(cueValue), std::memory_order_release);
}
