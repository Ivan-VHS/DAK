#ifndef DAK_NATIVE_HARDWARE_HPP
#define DAK_NATIVE_HARDWARE_HPP

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace dak::hardware {

struct ComputeAdapterSample {
    std::string name;
    std::uint64_t local_process_bytes = 0;
    std::uint64_t local_budget_bytes = 0;
    std::uint64_t shared_process_bytes = 0;
    std::uint64_t shared_budget_bytes = 0;
    bool local_memory_available = false;
    bool shared_memory_available = false;
    bool nvml_available = false;
    bool nvml_gpu_utilization_available = false;
    bool nvml_memory_utilization_available = false;
    double nvml_gpu_utilization_percent = -1.0;
    double nvml_memory_utilization_percent = -1.0;
    bool nvml_temperature_available = false;
    std::uint32_t nvml_temperature_celsius = 0;
    bool nvml_power_available = false;
    std::uint32_t nvml_power_milliwatts = 0;
    bool nvml_graphics_clock_available = false;
    std::uint32_t nvml_graphics_clock_mhz = 0;
    bool nvml_memory_clock_available = false;
    std::uint32_t nvml_memory_clock_mhz = 0;
    bool nvml_memory_available = false;
    std::uint64_t nvml_memory_total_bytes = 0;
    std::uint64_t nvml_memory_used_bytes = 0;
};

struct NvidiaGpuSample {
    std::string name;
    bool utilization_available = false;
    double gpu_utilization_percent = -1.0;
    double memory_utilization_percent = -1.0;
    bool memory_available = false;
    std::uint64_t memory_total_bytes = 0;
    std::uint64_t memory_used_bytes = 0;
    bool temperature_available = false;
    double temperature_celsius = -1.0;
    bool power_available = false;
    double power_watts = -1.0;
    bool graphics_clock_available = false;
    std::uint32_t graphics_clock_mhz = 0;
};

struct ComputeSample {
    bool supported = false;
    bool nvml_available = false;
    bool gpu_counter_available = false;
    bool npu_counter_available = false;
    bool nvidia_nvml_available = false;
    double gpu_engine_percent = -1.0;
    double npu_engine_percent = -1.0;
    std::uint64_t dedicated_video_bytes = 0;
    std::uint64_t dedicated_video_budget_bytes = 0;
    std::uint64_t shared_video_bytes = 0;
    std::string adapter_name;
    std::vector<ComputeAdapterSample> adapters;
    std::vector<NvidiaGpuSample> nvidia_gpus;
    std::string detail;
};

struct DriverDevice {
    std::string instance_id;
    std::string description;
    std::string manufacturer;
    std::string device_class;
    std::string driver_service;
    std::string driver_version;
    bool started = false;
    bool has_problem = false;
    bool state_change_allowed = false;
};

struct GamepadState {
    unsigned index = 0;
    std::string name;
    std::string provider;
    bool supports_vibration = false;
    bool connected = false;
    std::uint16_t buttons = 0;
    std::uint8_t left_trigger = 0;
    std::uint8_t right_trigger = 0;
    std::int16_t left_x = 0;
    std::int16_t left_y = 0;
    std::int16_t right_x = 0;
    std::int16_t right_y = 0;
};

struct AudioEndpoint {
    std::string id;
    std::string name;
    bool is_default = false;
    bool active = false;
};

struct OperationResult {
    bool succeeded = false;
    std::string message;
    bool reboot_required = false;
};

struct TensorInput {
    std::string name;
    std::string element_type; // float32, float64, int64, int32, uint8
    std::vector<std::int64_t> shape;
    std::vector<double> values;
};

struct TensorOutput {
    std::string name;
    std::string element_type;
    std::vector<std::int64_t> shape;
    std::vector<double> values;
};

struct TensorDescriptor {
    std::string name;
    std::string element_type;
    // Negative dimensions denote model-dynamic axes and must be resolved before inference.
    std::vector<std::int64_t> shape;
};

struct ModelMetadata {
    bool succeeded = false;
    bool runtime_available = false;
    std::string runtime_version;
    std::string error;
    std::vector<TensorDescriptor> inputs;
    std::vector<TensorDescriptor> outputs;
};

struct InferenceResult {
    bool succeeded = false;
    bool runtime_available = false;
    std::string provider;
    std::string error;
    std::vector<TensorOutput> outputs;
};

ComputeSample sample_compute_devices();
std::vector<DriverDevice> list_manageable_drivers();
OperationResult set_driver_device_enabled(const std::string& instance_id,
                                         bool enabled,
                                         bool operator_confirmed);
OperationResult install_driver_package_for_device(const std::string& instance_id,
                                                   const std::filesystem::path& inf_path,
                                                   bool operator_confirmed);
OperationResult rollback_driver_for_device(const std::string& instance_id,
                                           bool operator_confirmed);
std::vector<GamepadState> read_gamepads();
OperationResult set_gamepad_vibration(unsigned index, std::uint16_t left_motor,
                                      std::uint16_t right_motor,
                                      bool operator_confirmed);
std::vector<AudioEndpoint> list_audio_endpoints();
OperationResult route_audio_pcm_to_endpoint(const std::string& endpoint_id,
                                            std::uint32_t sample_rate,
                                            std::uint16_t channels,
                                            const std::vector<float>& interleaved_samples,
                                            bool operator_confirmed);
OperationResult play_audio_test_tone(const std::string& endpoint_id,
                                     bool operator_confirmed);
OperationResult route_audio_wav_to_endpoint(const std::string& endpoint_id,
                                            const std::filesystem::path& wav_path,
                                            bool operator_confirmed);

bool onnx_runtime_available();
bool onnx_directml_available();
bool onnx_plugin_ep_available();
std::string onnx_runtime_version();
ModelMetadata inspect_onnx_model(const std::filesystem::path& model_path);
InferenceResult run_onnx_model(const std::filesystem::path& model_path,
                               const std::vector<TensorInput>& inputs,
                               const std::string& execution_provider = "cpu",
                               const std::filesystem::path& provider_library_path = {});

} // namespace dak::hardware

#endif