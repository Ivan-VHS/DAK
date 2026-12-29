#include "sample_quality.hpp"

#include "audio_diagnostics.hpp"
#include "audio_loudness.hpp"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

namespace ventu {
namespace {

constexpr std::uint64_t kMinimumRoundBudget = 654u;
constexpr std::uint64_t kMaximumRoundBudget = 6548531251ull;
constexpr unsigned kMaximumExecutedRounds = 8u;
constexpr std::size_t kMaximumFftSize = 4096u;
constexpr double kPi = 3.14159265358979323846;
constexpr double kDbFloor = -120.0;

double toDb(double linear) noexcept {
    if (!std::isfinite(linear) || linear <= 0.0) return kDbFloor;
    return std::max(kDbFloor, 20.0 * std::log10(linear));
}

bool closeEnough(double left, double right) noexcept {
    return std::abs(left - right) <= 1.0e-9;
}

SampleQualityGrade gradeFor(unsigned score) noexcept {
    if (score >= 92u) return SampleQualityGrade::Excellent;
    if (score >= 82u) return SampleQualityGrade::Strong;
    if (score >= 70u) return SampleQualityGrade::Usable;
    if (score >= 50u) return SampleQualityGrade::NeedsWork;
    return SampleQualityGrade::Rejected;
}

void addIssue(SampleQualityReport& report, const char* code,
              SampleQualitySeverity severity, const char* dimension,
              std::string message, std::string recommendation, unsigned penalty = 0u) {
    report.issues.push_back({
        code, severity, dimension, std::move(message), std::move(recommendation)
    });
    report.technicalScore = penalty >= report.technicalScore
        ? 0u
        : report.technicalScore - penalty;
}

std::size_t chooseFftSize(std::size_t frames) noexcept {
    const std::size_t limit = std::min(frames, kMaximumFftSize);
    std::size_t size = 1u;
    while (size <= limit / 2u) size *= 2u;
    return size;
}

SampleSpectrumReport analyzeSpectrum(const AudioBuffer& audio, std::size_t frames) {
    SampleSpectrumReport report;
    const auto fftSize = chooseFftSize(frames);
    if (fftSize < 64u) return report;

    const auto channels = static_cast<std::size_t>(audio.channels);
    const auto start = (frames - fftSize) / 2u;
    std::vector<std::complex<double>> bins(fftSize);

    for (std::size_t frame = 0u; frame < fftSize; ++frame) {
        double mono = 0.0;
        for (std::size_t channel = 0u; channel < channels; ++channel) {
            mono += static_cast<double>(audio.samples[(start + frame) * channels + channel]);
        }
        mono /= static_cast<double>(channels);
        const double window = 0.5 * (1.0 - std::cos(
            2.0 * kPi * static_cast<double>(frame) / static_cast<double>(fftSize - 1u)));
        bins[frame] = {mono * window, 0.0};
    }

    for (std::size_t index = 1u, reversed = 0u; index < fftSize; ++index) {
        std::size_t bit = fftSize >> 1u;
        while ((reversed & bit) != 0u) {
            reversed ^= bit;
            bit >>= 1u;
        }
        reversed ^= bit;
        if (index < reversed) std::swap(bins[index], bins[reversed]);
    }

    for (std::size_t length = 2u; length <= fftSize; length <<= 1u) {
        const double angle = -2.0 * kPi / static_cast<double>(length);
        const std::complex<double> step(std::cos(angle), std::sin(angle));
        for (std::size_t offset = 0u; offset < fftSize; offset += length) {
            std::complex<double> rotation(1.0, 0.0);
            const std::size_t half = length / 2u;
            for (std::size_t index = 0u; index < half; ++index) {
                const auto even = bins[offset + index];
                const auto odd = bins[offset + index + half] * rotation;
                bins[offset + index] = even + odd;
                bins[offset + index + half] = even - odd;
                rotation *= step;
            }
        }
    }

    const double frequencyStep = static_cast<double>(audio.sampleRate) /
                                 static_cast<double>(fftSize);
    const double nyquist = static_cast<double>(audio.sampleRate) * 0.5;
    double totalPower = 0.0;
    double weightedFrequency = 0.0;
    double logPowerSum = 0.0;
    double arithmeticPowerSum = 0.0;
    std::size_t spectralBinCount = 0u;

    for (std::size_t index = 1u; index <= fftSize / 2u; ++index) {
        const double frequency = static_cast<double>(index) * frequencyStep;
        const double power = std::norm(bins[index]);
        if (!std::isfinite(power) || power < 0.0) return report;
        totalPower += power;
        weightedFrequency += frequency * power;
        logPowerSum += std::log(std::max(power, 1.0e-24));
        arithmeticPowerSum += power;
        ++spectralBinCount;

        std::size_t band = 4u;
        if (frequency < 60.0) band = 0u;
        else if (frequency < 250.0) band = 1u;
        else if (frequency < 2000.0) band = 2u;
        else if (frequency < 8000.0) band = 3u;
        report.bandEnergyRatio[band] += power;
    }

    if (totalPower <= 1.0e-24 || spectralBinCount == 0u) return report;
    report.centroidHz = weightedFrequency / totalPower;
    const double arithmeticMean = arithmeticPowerSum / static_cast<double>(spectralBinCount);
    const double geometricMean = std::exp(
        logPowerSum / static_cast<double>(spectralBinCount));
    report.flatness = arithmeticMean > 0.0
        ? std::clamp(geometricMean / arithmeticMean, 0.0, 1.0)
        : 0.0;
    for (double& ratio : report.bandEnergyRatio) ratio /= totalPower;
    report.valid = std::isfinite(report.centroidHz) &&
                   std::isfinite(report.flatness) && nyquist > 0.0;
    return report;
}

double maximumChannelDcOffset(const AudioBuffer& audio, std::size_t frames) {
    const auto channels = static_cast<std::size_t>(audio.channels);
    std::vector<double> sums(channels, 0.0);
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        for (std::size_t channel = 0u; channel < channels; ++channel) {
            sums[channel] += static_cast<double>(
                audio.samples[frame * channels + channel]);
        }
    }

    double maximum = 0.0;
    const double frameCount = static_cast<double>(frames);
    for (double sum : sums) {
        maximum = std::max(maximum, std::abs(sum / frameCount));
    }
    return maximum;
}

double monoFoldDownRatio(const AudioBuffer& audio, std::size_t frames) {
    double monoPower = 0.0;
    double stereoPower = 0.0;
    for (std::size_t frame = 0u; frame < frames; ++frame) {
        const double left = static_cast<double>(audio.samples[frame * 2u]);
        const double right = static_cast<double>(audio.samples[frame * 2u + 1u]);
        const double mono = (left + right) * 0.5;
        monoPower += mono * mono;
        stereoPower += (left * left + right * right) * 0.5;
    }
    if (stereoPower <= 1.0e-24) return 0.0;
    return std::sqrt(monoPower / stereoPower);
}

SampleQualityReport analyzeOnce(const AudioBuffer& audio,
                                const SampleQualityProfile& profile,
                                std::uint64_t roundBudget) {
    SampleQualityReport report;
    report.requestedRoundBudget = roundBudget;
    report.sampleRate = audio.sampleRate;
    report.channels = audio.channels;

    const auto diagnostics = analyzeAudio(audio, profile.clippingThreshold);
    if (!diagnostics.valid) {
        report.message = diagnostics.message;
        report.issues.push_back({
            "sample.input.invalid", SampleQualitySeverity::Error, "structure",
            diagnostics.message, "Проверьте WAV/PCM, sample rate, число каналов и целостность кадров."
        });
        return report;
    }

    const std::size_t frames = diagnostics.frames;
    report.frames = frames;
    report.durationSeconds = static_cast<double>(frames) /
                             static_cast<double>(audio.sampleRate);
    report.samplePeakDbfs = toDb(diagnostics.peak);
    report.rmsDbfs = toDb(diagnostics.rms);
    report.crestDb = diagnostics.crestDb;
    report.dcOffset = maximumChannelDcOffset(audio, frames);
    report.clippingRatio = static_cast<double>(diagnostics.clippedSamples) /
                           static_cast<double>(diagnostics.sampleCount);
    report.attackToBodyRatio = diagnostics.rms > 1.0e-12
        ? diagnostics.attackWindowRms / diagnostics.rms
        : 0.0;
    report.stereoCorrelation = diagnostics.stereoCorrelation;
    report.stereoCorrelationValid = diagnostics.stereoCorrelationValid;

    const AudioStats signalStats = measure(audio);
    report.truePeakDbtp = toDb(signalStats.interSamplePeakEstimate);

    if (audio.channels == 2) {
        report.monoFoldDownAvailable = true;
        report.monoFoldDownRmsRatio = monoFoldDownRatio(audio, frames);
    }

    const auto loudness = analyzeIntegratedLoudness(audio);
    if (loudness.valid && loudness.integratedLufs.has_value()) {
        report.integratedLufs = loudness.integratedLufs;
    }
    report.spectrum = analyzeSpectrum(audio, frames);

    report.valid = true;
    report.technicalScore = 100u;
    report.message = "ok";

    if (report.durationSeconds < profile.minimumDurationSeconds ||
        report.durationSeconds > profile.maximumDurationSeconds) {
        addIssue(report, "sample.duration.out_of_profile", SampleQualitySeverity::Warning,
                 "structure", "Длительность вне выбранного профиля.",
                 "Проверьте, что выбран правильный тип материала и нет лишней тишины.", 5u);
    }

    if (diagnostics.silent) {
        addIssue(report, "sample.signal.silent", SampleQualitySeverity::Error,
                 "signal", "В файле обнаружена цифровая тишина.",
                 "Проверьте исходный рендер, маршрутизацию и уровень сигнала.", 100u);
    } else if (report.rmsDbfs < profile.minimumRmsDbfs) {
        addIssue(report, "sample.signal.too_quiet", SampleQualitySeverity::Warning,
                 "signal", "Средний уровень очень низкий относительно профиля.",
                 "Проверьте gain staging и убедитесь, что полезный сигнал не потерян.", 12u);
    }

    if (diagnostics.clippedSamples > 0u) {
        const bool substantial = report.clippingRatio >= 0.001;
        addIssue(report, "sample.peak.clipping", substantial
                     ? SampleQualitySeverity::Error : SampleQualitySeverity::Warning,
                 "peak", "Обнаружены отсчёты на пороге цифрового клиппинга.",
                 "Уменьшите уровень до клиппирующего этапа; не пытайтесь лечить клиппинг простым снижением громкости после него.",
                 substantial ? 30u : 16u);
    }

    if (report.truePeakDbtp > profile.truePeakCeilingDbtp) {
        addIssue(report, "sample.peak.true_peak_headroom", SampleQualitySeverity::Warning,
                 "peak", "Оценка true peak выше заданного потолка.",
                 "Оставьте запас true peak; для финального мастера используйте true-peak limiter.", 8u);
    }

    if (report.dcOffset > profile.maximumDcOffset) {
        addIssue(report, "sample.signal.dc_offset", SampleQualitySeverity::Warning,
                 "signal", "DC offset превышает допустимое значение профиля.",
                 "Удалите постоянную составляющую на рабочей копии и повторно проверьте низкочастотный хвост.", 12u);
    }

    if (diagnostics.stereoCorrelationValid &&
        diagnostics.stereoCorrelation < profile.monoCorrelationFloor) {
        const bool severe = report.monoFoldDownAvailable &&
                            report.monoFoldDownRmsRatio < 0.25;
        addIssue(report, "sample.stereo.phase_cancellation",
                 severe ? SampleQualitySeverity::Error : SampleQualitySeverity::Warning,
                 "stereo", "Стереосигнал может заметно терять энергию при сведении в моно.",
                 "Проверьте полярность, ширину и фазу боковой составляющей; сравните стерео и mono fold-down.",
                 severe ? 18u : 9u);
    }

    if (profile.targetIntegratedLufs.has_value()) {
        if (report.integratedLufs.has_value()) {
            const double delta = std::abs(*report.integratedLufs -
                                          *profile.targetIntegratedLufs);
            if (delta > profile.loudnessToleranceDb) {
                addIssue(report, "sample.loudness.out_of_target", SampleQualitySeverity::Warning,
                         "loudness", "Интегральная громкость отличается от цели профиля.",
                         "Сопоставьте целевую громкость с назначением материала; не нормализуйте one-shot по LUFS всего трека.",
                         delta > profile.loudnessToleranceDb * 2.0 ? 8u : 4u);
            }
        } else {
            report.issues.push_back({
                "sample.loudness.unavailable", SampleQualitySeverity::Info, "loudness",
                "LUFS не рассчитан: сигнал короче 400 мс, ниже абсолютного gate или вне поддерживаемой конфигурации.",
                "Для коротких one-shot оценивайте peak, RMS, транзиент и хвост; отсутствие LUFS не является провалом."
            });
        }
    } else if (!report.integratedLufs.has_value()) {
        report.issues.push_back({
            "sample.loudness.unavailable", SampleQualitySeverity::Info, "loudness",
            "Интегральный LUFS недоступен для этого сигнала или его длительности.",
            "Это нормально для короткого one-shot; используйте остальные измерения."
        });
    }

    if (report.spectrum.valid) {
        if (report.spectrum.centroidHz < 80.0) {
            report.issues.push_back({
                "sample.spectrum.low_centroid", SampleQualitySeverity::Info, "spectrum",
                "Спектральный центр тяжести находится в очень низкой области.",
                "Сравните с назначением звука: это может быть корректный sub/bass, а не дефект."
            });
        }
    } else {
        report.issues.push_back({
            "sample.spectrum.unavailable", SampleQualitySeverity::Info, "spectrum",
            "Для устойчивой спектральной оценки недостаточно данных.",
            "Используйте более длинный фрагмент или трактуйте спектральные данные как unavailable."
        });
    }

    report.technicalScore = std::min(report.technicalScore, 100u);
    report.grade = gradeFor(report.technicalScore);
    const bool hasError = std::any_of(report.issues.begin(), report.issues.end(),
        [](const SampleQualityIssue& issue) {
            return issue.severity == SampleQualitySeverity::Error;
        });
    report.passed = report.technicalScore >= profile.passingScore && !hasError;
    if (!report.passed) report.message = "quality gate did not pass";
    return report;
}

bool sameEvidence(const SampleQualityReport& left,
                  const SampleQualityReport& right) noexcept {
    if (left.valid != right.valid || left.passed != right.passed ||
        left.technicalScore != right.technicalScore || left.issues.size() != right.issues.size() ||
        left.frames != right.frames || left.sampleRate != right.sampleRate ||
        left.channels != right.channels) {
        return false;
    }
    if (!closeEnough(left.samplePeakDbfs, right.samplePeakDbfs) ||
        !closeEnough(left.truePeakDbtp, right.truePeakDbtp) ||
        !closeEnough(left.rmsDbfs, right.rmsDbfs) ||
        !closeEnough(left.crestDb, right.crestDb) ||
        !closeEnough(left.dcOffset, right.dcOffset) ||
        !closeEnough(left.clippingRatio, right.clippingRatio) ||
        !closeEnough(left.attackToBodyRatio, right.attackToBodyRatio) ||
        !closeEnough(left.stereoCorrelation, right.stereoCorrelation) ||
        !closeEnough(left.monoFoldDownRmsRatio, right.monoFoldDownRmsRatio) ||
        !closeEnough(left.durationSeconds, right.durationSeconds) ||
        left.spectrum.valid != right.spectrum.valid) {
        return false;
    }
    if (left.integratedLufs.has_value() != right.integratedLufs.has_value()) return false;
    if (left.integratedLufs.has_value() &&
        !closeEnough(*left.integratedLufs, *right.integratedLufs)) return false;
    if (left.spectrum.valid) {
        if (!closeEnough(left.spectrum.centroidHz, right.spectrum.centroidHz) ||
            !closeEnough(left.spectrum.flatness, right.spectrum.flatness)) return false;
        for (std::size_t index = 0u; index < left.spectrum.bandEnergyRatio.size(); ++index) {
            if (!closeEnough(left.spectrum.bandEnergyRatio[index],
                             right.spectrum.bandEnergyRatio[index])) return false;
        }
    }
    for (std::size_t index = 0u; index < left.issues.size(); ++index) {
        if (left.issues[index].code != right.issues[index].code ||
            left.issues[index].severity != right.issues[index].severity) return false;
    }
    return true;
}

} // namespace

bool validateSampleQualitySettings(const SampleQualityProfile& profile,
                                   const SampleQualityOptions& options,
                                   std::string& error) {
    error.clear();
    if (!std::isfinite(profile.clippingThreshold) ||
        profile.clippingThreshold <= 0.0 || profile.clippingThreshold > 1.0) {
        error = "clipping threshold must be finite and in (0, 1].";
        return false;
    }
    if (!std::isfinite(profile.maximumDcOffset) || profile.maximumDcOffset < 0.0 ||
        !std::isfinite(profile.truePeakCeilingDbtp) ||
        profile.truePeakCeilingDbtp < -24.0 || profile.truePeakCeilingDbtp > 0.0 ||
        !std::isfinite(profile.monoCorrelationFloor) ||
        profile.monoCorrelationFloor < -1.0 || profile.monoCorrelationFloor > 1.0) {
        error = "signal quality thresholds are outside their supported ranges.";
        return false;
    }
    if (!std::isfinite(profile.minimumRmsDbfs) || profile.minimumRmsDbfs < -120.0 ||
        profile.minimumRmsDbfs > 0.0 ||
        !std::isfinite(profile.minimumDurationSeconds) ||
        !std::isfinite(profile.maximumDurationSeconds) ||
        profile.minimumDurationSeconds <= 0.0 ||
        profile.maximumDurationSeconds < profile.minimumDurationSeconds) {
        error = "duration and RMS thresholds are invalid.";
        return false;
    }
    if (!std::isfinite(profile.loudnessToleranceDb) ||
        profile.loudnessToleranceDb < 0.0 || profile.loudnessToleranceDb > 24.0 ||
        profile.passingScore > 100u) {
        error = "loudness tolerance or passing score is invalid.";
        return false;
    }
    if (profile.targetIntegratedLufs.has_value() &&
        (!std::isfinite(*profile.targetIntegratedLufs) ||
         *profile.targetIntegratedLufs < -70.0 || *profile.targetIntegratedLufs > 0.0)) {
        error = "target integrated loudness must be between -70 and 0 LUFS.";
        return false;
    }
    if (options.maxRounds < kMinimumRoundBudget ||
        options.maxRounds > kMaximumRoundBudget) {
        error = "round budget must be between 654 and 6548531251.";
        return false;
    }
    if (options.stableRounds < 2u || options.stableRounds > kMaximumExecutedRounds) {
        error = "stable rounds must be between 2 and 8.";
        return false;
    }
    return true;
}

SampleQualityReport analyzeSampleQuality(const AudioBuffer& audio,
                                         const SampleQualityProfile& profile,
                                         const SampleQualityOptions& options) {
    std::string settingsError;
    if (!validateSampleQualitySettings(profile, options, settingsError)) {
        SampleQualityReport invalid;
        invalid.requestedRoundBudget = options.maxRounds;
        invalid.message = settingsError;
        invalid.issues.push_back({
            "sample.quality.settings_invalid", SampleQualitySeverity::Error, "configuration",
            settingsError, "Исправьте профиль и ограничение кругов проверки."
        });
        return invalid;
    }

    const unsigned roundsLimit = static_cast<unsigned>(
        std::min<std::uint64_t>(options.maxRounds, kMaximumExecutedRounds));
    SampleQualityReport stableReport;
    unsigned consecutiveStable = 0u;

    for (unsigned round = 0u; round < roundsLimit; ++round) {
        auto current = analyzeOnce(audio, profile, options.maxRounds);
        current.roundsExecuted = round + 1u;
        if (round == 0u) {
            stableReport = std::move(current);
            consecutiveStable = 1u;
        } else if (sameEvidence(stableReport, current)) {
            ++consecutiveStable;
        } else {
            stableReport = std::move(current);
            consecutiveStable = 1u;
        }
        stableReport.roundsExecuted = round + 1u;

        if (consecutiveStable >= options.stableRounds) {
            stableReport.converged = true;
            break;
        }
    }

    if (!stableReport.converged && roundsLimit == kMaximumExecutedRounds) {
        stableReport.roundSafetyCapReached = true;
        stableReport.issues.push_back({
            "sample.quality.round_safety_cap", SampleQualitySeverity::Warning, "verification",
            "Проверка достигла внутреннего лимита повторных полных проходов.",
            "Проверьте детерминизм анализаторов и повторите аудит после устранения причины."
        });
    }

    return stableReport;
}

const char* toString(SampleQualityGrade grade) noexcept {
    switch (grade) {
        case SampleQualityGrade::Rejected: return "Rejected";
        case SampleQualityGrade::NeedsWork: return "Needs work";
        case SampleQualityGrade::Usable: return "Usable";
        case SampleQualityGrade::Strong: return "Strong";
        case SampleQualityGrade::Excellent: return "Excellent";
    }
    return "Rejected";
}

const char* toString(SampleQualitySeverity severity) noexcept {
    switch (severity) {
        case SampleQualitySeverity::Info: return "Info";
        case SampleQualitySeverity::Warning: return "Warning";
        case SampleQualitySeverity::Error: return "Error";
    }
    return "Error";
}

} // namespace ventu
