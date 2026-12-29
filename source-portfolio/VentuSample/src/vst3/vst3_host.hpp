#pragma once

#include "daw_engine.hpp"

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace ventu::daw {

struct Vst3PluginDescriptor final {
    std::string modulePath;
    std::string classId;
    std::string name;
    std::string vendor;
    std::string version;
};

struct Vst3ParameterInfo final {
    std::uint32_t id{0u};
    std::string title;
    std::string shortTitle;
    std::string units;
    std::int32_t stepCount{0};
    double defaultValue{0.0};
    double currentValue{0.0};
    bool canAutomate{false};
    bool readOnly{false};
    bool bypass{false};
};

// VST3 native modules execute in-process. Scan/load only plug-ins from trusted locations.
class Vst3AudioInsert final : public AudioProcessor {
public:
    [[nodiscard]] static std::vector<Vst3PluginDescriptor> scanInstalled(std::string& error);
    [[nodiscard]] static std::vector<Vst3PluginDescriptor> scanModules(
        const std::vector<std::filesystem::path>& modulePaths, std::string& error);
    [[nodiscard]] static std::shared_ptr<Vst3AudioInsert> load(
        const std::filesystem::path& modulePath, const std::string& classId,
        std::string& error);

    ~Vst3AudioInsert() override;
    Vst3AudioInsert(const Vst3AudioInsert&) = delete;
    Vst3AudioInsert& operator=(const Vst3AudioInsert&) = delete;

    [[nodiscard]] const Vst3PluginDescriptor& descriptor() const noexcept;
    [[nodiscard]] std::vector<Vst3ParameterInfo> parameters() const;
    // Call from the control/UI thread. Parameter changes are transferred to the render thread.
    [[nodiscard]] bool setParameterNormalized(std::uint32_t id, double value,
                                              std::int32_t sampleOffset = 0) noexcept;

    [[nodiscard]] bool prepare(unsigned sampleRate, std::size_t maxBlockFrames,
                               std::string& error) override;
    [[nodiscard]] bool process(float* left, float* right, std::size_t frames) noexcept override;
    void reset() noexcept override;
    [[nodiscard]] std::size_t latencyFrames() const noexcept override;
    [[nodiscard]] std::size_t tailFrames() const noexcept override;

private:
    struct Impl;
    explicit Vst3AudioInsert(std::unique_ptr<Impl> impl) noexcept;
    std::unique_ptr<Impl> impl_;
};

} // namespace ventu::daw
