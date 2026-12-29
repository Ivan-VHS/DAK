#include "vst3_host.hpp"

#include "public.sdk/source/vst/hosting/hostclasses.h"
#include "public.sdk/source/vst/hosting/module.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"
#include "public.sdk/source/vst/hosting/plugprovider.h"
#include "public.sdk/source/vst/utility/stringconvert.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstprocesscontext.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <string>
#include <utility>

namespace ventu::daw {
using namespace Steinberg;
using namespace Steinberg::Vst;
namespace {
constexpr std::uint32_t kParameterQueueSize = 1024u;
constexpr std::uint32_t kParameterQueueMask = kParameterQueueSize - 1u;
constexpr std::size_t kMaximumParametersPerBlock = 256u;
constexpr std::int32_t kMaximumPointsPerParameter = 5;
using namespace Steinberg;
using namespace Steinberg::Vst;

HostApplication& hostApplication() {
    static HostApplication application;
    return application;
}
} // namespace

struct Vst3AudioInsert::Impl final {
    struct ParameterEvent final {
        ParamID id{0u};
        ParamValue value{0.0};
        std::int32_t sampleOffset{0};
    };

    VST3::Hosting::Module::Ptr module;
    IPtr<PlugProvider> provider;
    IPtr<IComponent> component;
    FUnknownPtr<IAudioProcessor> processor;
    IPtr<IEditController> controller;
    Vst3PluginDescriptor plugin;
    ParameterChanges inputParameters{static_cast<int32>(kMaximumParametersPerBlock)};
    ProcessContext processContext{};
    std::array<ParameterEvent, kParameterQueueSize> parameterQueue{};
    std::atomic<std::uint32_t> parameterWrite{0u};
    std::atomic<std::uint32_t> parameterRead{0u};
    std::vector<float> outputLeft;
    std::vector<float> outputRight;
    std::vector<float> monoInput;
    std::vector<float> monoOutput;
    std::size_t maxBlockFrames{0u};
    unsigned sampleRate{0u};
    int32 inputChannels{0};
    int32 outputChannels{0};
    std::size_t latency{0u};
    std::size_t tail{0u};
    std::uint64_t processPosition{0u};
    bool active{false};
    bool processing{false};

    void shutdown() noexcept {
        if (processing && processor) {
            processor->setProcessing(false);
            processing = false;
        }
        if (active && component) {
            component->setActive(false);
            active = false;
        }
        maxBlockFrames = 0u;
        sampleRate = 0u;
        inputChannels = 0;
        outputChannels = 0;
        latency = 0u;
        tail = 0u;
        processPosition = 0u;
        outputLeft.clear();
        outputRight.clear();
        monoInput.clear();
        monoOutput.clear();
    }

    bool open(const std::filesystem::path& modulePath, const std::string& classId,
              std::string& error) {
        PluginContextFactory::instance().setPluginContext(&hostApplication());
        module = VST3::Hosting::Module::create(modulePath.string(), error);
        if (!module) return false;

        auto factory = module->getFactory();
        const auto classes = factory.classInfos();
        const auto found = std::find_if(classes.begin(), classes.end(),
            [&classId](const VST3::Hosting::ClassInfo& candidate) {
                return candidate.category() == kVstAudioEffectClass &&
                    (classId.empty() || candidate.ID().toString() == classId);
            });
        if (found == classes.end()) {
            error = classId.empty() ? "VST3 module contains no audio-effect class"
                                    : "VST3 audio-effect class ID was not found in the module";
            return false;
        }

        plugin.modulePath = modulePath.string();
        plugin.classId = found->ID().toString();
        plugin.name = found->name();
        plugin.vendor = found->vendor();
        plugin.version = found->version();

        provider = owned(new PlugProvider(factory, *found, true));
        if (!provider || !provider->initialize()) {
            error = "Steinberg PlugProvider could not initialize the VST3 component/controller";
            return false;
        }
        component = provider->getComponentPtr();
        controller = provider->getControllerPtr();
        if (!component) {
            error = "VST3 module initialized without an IComponent";
            return false;
        }
        processor = component;
        if (!processor) {
            error = "VST3 audio-effect class does not implement IAudioProcessor";
            return false;
        }
        return true;
    }

    bool prepare(unsigned rate, std::size_t block, std::string& error) {
        shutdown();
        if (!component || !processor) {
            error = "VST3 component is not loaded";
            return false;
        }
        if (rate < 8000u || rate > 192000u || block == 0u ||
            block > static_cast<std::size_t>(std::numeric_limits<int32>::max())) {
            error = "VST3 sample rate or maximum block size is outside the supported range";
            return false;
        }
        if (processor->canProcessSampleSize(kSample32) != kResultTrue) {
            error = "VST3 plug-in does not support 32-bit float processing";
            return false;
        }

        const int32 inputBusCount = component->getBusCount(kAudio, kInput);
        const int32 outputBusCount = component->getBusCount(kAudio, kOutput);
        if (inputBusCount != 1 || outputBusCount != 1) {
            error = "Ventu VST3 insert v1 supports one main audio input bus and one main output bus; multi-bus/sidechain plug-ins are not supported yet";
            return false;
        }
        BusInfo inputInfo{}, outputInfo{};
        if (component->getBusInfo(kAudio, kInput, 0, inputInfo) != kResultOk ||
            component->getBusInfo(kAudio, kOutput, 0, outputInfo) != kResultOk) {
            error = "VST3 plug-in could not describe its main audio buses";
            return false;
        }
        if ((inputInfo.channelCount != 1 && inputInfo.channelCount != 2) ||
            (outputInfo.channelCount != 1 && outputInfo.channelCount != 2)) {
            error = "Ventu VST3 insert v1 supports mono/stereo main buses only";
            return false;
        }

        SpeakerArrangement inputArrangement =
            inputInfo.channelCount == 1 ? SpeakerArr::kMono : SpeakerArr::kStereo;
        SpeakerArrangement outputArrangement =
            outputInfo.channelCount == 1 ? SpeakerArr::kMono : SpeakerArr::kStereo;
        if (processor->setBusArrangements(&inputArrangement, 1, &outputArrangement, 1) != kResultTrue) {
            error = "VST3 plug-in rejected the requested mono/stereo main-bus arrangement";
            return false;
        }
        if (component->activateBus(kAudio, kInput, 0, true) != kResultOk ||
            component->activateBus(kAudio, kOutput, 0, true) != kResultOk) {
            error = "VST3 plug-in failed to activate its main audio buses";
            return false;
        }

        ProcessSetup setup{kRealtime, kSample32, static_cast<int32>(block),
                           static_cast<SampleRate>(rate)};
        if (processor->setupProcessing(setup) != kResultOk) {
            error = "VST3 IAudioProcessor::setupProcessing failed";
            return false;
        }
        if (component->setActive(true) != kResultOk) {
            error = "VST3 IComponent::setActive(true) failed";
            return false;
        }
        active = true;
        if (processor->setProcessing(true) != kResultOk) {
            error = "VST3 IAudioProcessor::setProcessing(true) failed";
            shutdown();
            return false;
        }
        processing = true;

        inputChannels = inputInfo.channelCount;
        outputChannels = outputInfo.channelCount;
        maxBlockFrames = block;
        sampleRate = rate;
        outputLeft.assign(block, 0.0f);
        outputRight.assign(block, 0.0f);
        monoInput.assign(inputChannels == 1 ? block : 0u, 0.0f);
        monoOutput.assign(outputChannels == 1 ? block : 0u, 0.0f);
        latency = static_cast<std::size_t>(processor->getLatencySamples());
        const auto pluginTail = processor->getTailSamples();
        tail = pluginTail == std::numeric_limits<uint32>::max()
            ? std::numeric_limits<std::size_t>::max()
            : static_cast<std::size_t>(pluginTail);
        processContext = {};
        processContext.sampleRate = static_cast<double>(rate);
        processContext.tempo = 120.0;
        parameterRead.store(parameterWrite.load(std::memory_order_acquire), std::memory_order_release);
        inputParameters.clearQueue();
        processPosition = 0u;
        return true;
    }

    bool process(float* left, float* right, std::size_t frames) noexcept {
        if (!processing || !processor || left == nullptr || right == nullptr ||
            frames == 0u || frames > maxBlockFrames ||
            frames > static_cast<std::size_t>(std::numeric_limits<int32>::max())) return false;

        std::array<Sample32*, 2> inputPointers{};
        std::array<Sample32*, 2> outputPointers{};
        if (inputChannels == 1) {
            for (std::size_t frame = 0u; frame < frames; ++frame)
                monoInput[frame] = (left[frame] + right[frame]) * 0.5f;
            inputPointers[0] = monoInput.data();
        } else {
            inputPointers[0] = left;
            inputPointers[1] = right;
        }
        if (outputChannels == 1) {
            outputPointers[0] = monoOutput.data();
        } else {
            outputPointers[0] = outputLeft.data();
            outputPointers[1] = outputRight.data();
        }

        inputParameters.clearQueue();
        auto read = parameterRead.load(std::memory_order_relaxed);
        const auto write = parameterWrite.load(std::memory_order_acquire);
        std::size_t consumed = 0u;
        while (read != write && consumed < kParameterQueueSize) {
            const auto event = parameterQueue[read];
            read = (read + 1u) & kParameterQueueMask;
            ++consumed;

            bool parameterQueueExists = false;
            const auto existingCount = inputParameters.getParameterCount();
            for (int32 parameterIndex = 0; parameterIndex < existingCount; ++parameterIndex) {
                const auto* existing = inputParameters.getParameterData(parameterIndex);
                if (existing && existing->getParameterId() == event.id) {
                    parameterQueueExists = true;
                    break;
                }
            }
            if (!parameterQueueExists &&
                static_cast<std::size_t>(existingCount) >= kMaximumParametersPerBlock) continue;
            int32 queueIndex = 0;
            IParamValueQueue* queue = inputParameters.addParameterData(event.id, queueIndex);
            if (!queue || queue->getPointCount() >= kMaximumPointsPerParameter) continue;
            const auto offset = std::clamp(event.sampleOffset, 0,
                static_cast<int32>(frames - 1u));
            queue->addPoint(offset, event.value, queueIndex);
        }
        parameterRead.store(read, std::memory_order_release);

        AudioBusBuffers inputBus{}, outputBus{};
        inputBus.numChannels = inputChannels;
        inputBus.channelBuffers32 = inputPointers.data();
        inputBus.silenceFlags = 0u;
        outputBus.numChannels = outputChannels;
        outputBus.channelBuffers32 = outputPointers.data();
        outputBus.silenceFlags = 0u;

        processContext.state = ProcessContext::kPlaying | ProcessContext::kContTimeValid;
        processContext.continousTimeSamples = static_cast<TSamples>(processPosition);
        processContext.projectTimeSamples = static_cast<TSamples>(processPosition);
        ProcessData data;
        data.processMode = kRealtime;
        data.symbolicSampleSize = kSample32;
        data.numSamples = static_cast<int32>(frames);
        data.numInputs = 1;
        data.numOutputs = 1;
        data.inputs = &inputBus;
        data.outputs = &outputBus;
        data.inputParameterChanges = &inputParameters;
        data.processContext = &processContext;

        if (processor->process(data) != kResultOk) return false;
        if (outputChannels == 1) {
            for (std::size_t frame = 0u; frame < frames; ++frame)
                left[frame] = right[frame] = monoOutput[frame];
        } else {
            std::copy_n(outputLeft.data(), frames, left);
            std::copy_n(outputRight.data(), frames, right);
        }
        if (processPosition <= std::numeric_limits<std::uint64_t>::max() - frames)
            processPosition += static_cast<std::uint64_t>(frames);
        else
            processPosition = 0u;
        return true;
    }

    bool enqueueParameter(ParamID id, ParamValue value, int32 sampleOffset) noexcept {
        const auto write = parameterWrite.load(std::memory_order_relaxed);
        const auto next = (write + 1u) & kParameterQueueMask;
        if (next == parameterRead.load(std::memory_order_acquire)) return false;
        parameterQueue[write] = {id, value, sampleOffset};
        parameterWrite.store(next, std::memory_order_release);
        return true;
    }
};

Vst3AudioInsert::Vst3AudioInsert(std::unique_ptr<Impl> impl) noexcept : impl_(std::move(impl)) {}
Vst3AudioInsert::~Vst3AudioInsert() {
    if (impl_) impl_->shutdown();
}

std::vector<Vst3PluginDescriptor> Vst3AudioInsert::scanInstalled(std::string& error) {
    std::vector<std::filesystem::path> paths;
    for (const auto& path : VST3::Hosting::Module::getModulePaths()) paths.emplace_back(path);
    return scanModules(paths, error);
}

std::vector<Vst3PluginDescriptor> Vst3AudioInsert::scanModules(
    const std::vector<std::filesystem::path>& modulePaths, std::string& error) {
    error.clear();
    std::vector<Vst3PluginDescriptor> result;
    for (const auto& path : modulePaths) {
        std::string moduleError;
        auto module = VST3::Hosting::Module::create(path.string(), moduleError);
        if (!module) {
            if (!moduleError.empty()) error += path.string() + ": " + moduleError + "\n";
            continue;
        }
        const auto factory = module->getFactory();
        for (const auto& info : factory.classInfos()) {
            if (info.category() != Steinberg::Vst::kVstAudioEffectClass) continue;
            Vst3PluginDescriptor item;
            item.modulePath = path.string();
            item.classId = info.ID().toString();
            item.name = info.name();
            item.vendor = info.vendor();
            item.version = info.version();
            result.push_back(std::move(item));
        }
    }
    return result;
}

std::shared_ptr<Vst3AudioInsert> Vst3AudioInsert::load(
    const std::filesystem::path& modulePath, const std::string& classId, std::string& error) {
    auto impl = std::make_unique<Impl>();
    if (!impl->open(modulePath, classId, error)) return {};
    return std::shared_ptr<Vst3AudioInsert>(new Vst3AudioInsert(std::move(impl)));
}

const Vst3PluginDescriptor& Vst3AudioInsert::descriptor() const noexcept { return impl_->plugin; }

std::vector<Vst3ParameterInfo> Vst3AudioInsert::parameters() const {
    std::vector<Vst3ParameterInfo> result;
    if (!impl_ || !impl_->controller) return result;
    const auto count = std::max<int32>(0, impl_->controller->getParameterCount());
    result.reserve(static_cast<std::size_t>(count));
    for (int32 index = 0; index < count; ++index) {
        ParameterInfo info{};
        if (impl_->controller->getParameterInfo(index, info) != kResultOk) continue;
        Vst3ParameterInfo item;
        item.id = static_cast<std::uint32_t>(info.id);
        item.title = StringConvert::convert(info.title);
        item.shortTitle = StringConvert::convert(info.shortTitle);
        item.units = StringConvert::convert(info.units);
        item.stepCount = info.stepCount;
        item.defaultValue = info.defaultNormalizedValue;
        item.currentValue = impl_->controller->getParamNormalized(info.id);
        item.canAutomate = (info.flags & ParameterInfo::kCanAutomate) != 0;
        item.readOnly = (info.flags & ParameterInfo::kIsReadOnly) != 0;
        item.bypass = (info.flags & ParameterInfo::kIsBypass) != 0;
        result.push_back(std::move(item));
    }
    return result;
}

bool Vst3AudioInsert::setParameterNormalized(std::uint32_t id, double value,
                                             std::int32_t sampleOffset) noexcept {
    if (!impl_ || !impl_->controller || id == kNoParamId ||
        !std::isfinite(value) || value < 0.0 || value > 1.0 || sampleOffset < 0) return false;
    const auto paramId = static_cast<ParamID>(id);
    if (impl_->controller->setParamNormalized(paramId, value) != kResultOk) return false;
    return impl_->enqueueParameter(paramId, value, sampleOffset);
}

bool Vst3AudioInsert::prepare(unsigned sampleRate, std::size_t maxBlockFrames,
                              std::string& error) {
    if (!impl_) { error = "VST3 insert has no loaded module"; return false; }
    return impl_->prepare(sampleRate, maxBlockFrames, error);
}
bool Vst3AudioInsert::process(float* left, float* right, std::size_t frames) noexcept {
    return impl_ && impl_->process(left, right, frames);
}
void Vst3AudioInsert::reset() noexcept {
    if (!impl_) return;
    impl_->processPosition = 0u;
    impl_->parameterRead.store(impl_->parameterWrite.load(std::memory_order_acquire),
                               std::memory_order_release);
}
std::size_t Vst3AudioInsert::latencyFrames() const noexcept { return impl_ ? impl_->latency : 0u; }
std::size_t Vst3AudioInsert::tailFrames() const noexcept { return impl_ ? impl_->tail : 0u; }

} // namespace ventu::daw
