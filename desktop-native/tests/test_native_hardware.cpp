#include "native_hardware.hpp"

#include <algorithm>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>

int main(int argc, char **argv)
{
    const auto compute = dak::hardware::sample_compute_devices();
#ifdef _WIN32
    assert(compute.supported);
    assert(compute.adapters.size() <= 32);
    for (const auto& adapter : compute.adapters) {
        assert(!adapter.name.empty());
        if (adapter.local_memory_available) assert(adapter.local_budget_bytes > 0U);
        if (adapter.nvml_gpu_utilization_available)
            assert(adapter.nvml_gpu_utilization_percent >= 0.0 && adapter.nvml_gpu_utilization_percent <= 100.0);
        if (adapter.nvml_memory_utilization_available)
            assert(adapter.nvml_memory_utilization_percent >= 0.0 && adapter.nvml_memory_utilization_percent <= 100.0);
        if (adapter.nvml_temperature_available) assert(adapter.nvml_temperature_celsius <= 150U);
        if (adapter.nvml_power_available) assert(adapter.nvml_power_milliwatts > 0U);
        if (adapter.nvml_memory_available) {
            assert(adapter.nvml_memory_total_bytes > 0U);
            assert(adapter.nvml_memory_used_bytes <= adapter.nvml_memory_total_bytes);
        }
        assert(!adapter.nvml_available ||
            adapter.nvml_gpu_utilization_available || adapter.nvml_memory_utilization_available ||
            adapter.nvml_temperature_available || adapter.nvml_power_available ||
            adapter.nvml_graphics_clock_available || adapter.nvml_memory_clock_available ||
            adapter.nvml_memory_available);
    }
    const auto gamepads = dak::hardware::read_gamepads();
    assert(gamepads.size() <= 36);
    for (const auto& gamepad : gamepads) {
        if (gamepad.connected) {
            assert(!gamepad.name.empty());
            assert(!gamepad.provider.empty());
        }
    }
    const auto drivers = dak::hardware::list_manageable_drivers();
    for (const auto& device : drivers) {
        assert(device.state_change_allowed);
        assert(!device.instance_id.empty());
    }
    const auto audio = dak::hardware::list_audio_endpoints();
    for (const auto& endpoint : audio) {
        assert(!endpoint.id.empty());
        assert(!endpoint.name.empty());
    }
#else
    assert(!compute.supported);
    assert(!compute.nvml_available);
    assert(dak::hardware::read_gamepads().empty());
    assert(dak::hardware::list_manageable_drivers().empty());
    assert(dak::hardware::list_audio_endpoints().empty());
    const auto gamepad = dak::hardware::set_gamepad_vibration(0, 0, 0, true);
    assert(!gamepad.succeeded);
    const auto audio = dak::hardware::play_audio_test_tone("endpoint", true);
    assert(!audio.succeeded);
    const auto pcm = dak::hardware::route_audio_pcm_to_endpoint("endpoint", 48000, 2, {0.0f, 0.0f}, true);
    assert(!pcm.succeeded);
#endif
    const auto empty_inference = dak::hardware::run_onnx_model({}, {}, "cpu");
    assert(!empty_inference.succeeded);
    assert(!empty_inference.error.empty());
#ifdef DAK_HAS_ONNXRUNTIME
    assert(empty_inference.runtime_available);
#else
    assert(!empty_inference.runtime_available);
#endif
    const auto denied_gamepad = dak::hardware::set_gamepad_vibration(0, 65535, 65535, false);
    assert(!denied_gamepad.succeeded);
    const auto denied_audio = dak::hardware::play_audio_test_tone("endpoint", false);
    assert(!denied_audio.succeeded);
    const auto denied_pcm = dak::hardware::route_audio_pcm_to_endpoint("endpoint", 48000, 2, {0.0f, 0.0f}, false);
    assert(!denied_pcm.succeeded);
    const auto denied_driver = dak::hardware::set_driver_device_enabled("USB\\VID_0000&PID_0000", false, false);
    assert(!denied_driver.succeeded);
    if (dak::hardware::onnx_runtime_available() && argc > 1) {
        dak::hardware::TensorInput input_x;
        input_x.name = "X";
        input_x.element_type = "float32";
        input_x.shape = {1};
        input_x.values = {2.0};
        dak::hardware::TensorInput input_y;
        input_y.name = "Y";
        input_y.element_type = "float32";
        input_y.shape = {1};
        input_y.values = {3.0};
        const auto result = dak::hardware::run_onnx_model(
            std::filesystem::path(argv[1]), {input_x, input_y}, "cpu");
        if (!result.succeeded) {
            std::cerr << "Local ONNX CPU inference failed: " << result.error << '\n';
            return 2;
        }
        const auto output = std::find_if(result.outputs.begin(), result.outputs.end(),
            [](const dak::hardware::TensorOutput& value) { return value.name == "Z"; });
        assert(output != result.outputs.end());
        assert(output->values.size() == 1U);
        assert(std::abs(output->values[0] - 5.0) < 1e-6);
    }
#ifndef DAK_HAS_ONNXRUNTIME
    assert(!dak::hardware::onnx_runtime_available());
    assert(!empty_inference.runtime_available);
#else
    assert(dak::hardware::onnx_runtime_available());
    assert(empty_inference.runtime_available);
#endif
#ifndef DAK_HAS_ONNXRUNTIME_DML
    assert(!dak::hardware::onnx_directml_available());
#else
    assert(dak::hardware::onnx_directml_available());
#endif
#ifndef DAK_HAS_ORT_PLUGIN_EP
    assert(!dak::hardware::onnx_plugin_ep_available());
#else
    assert(dak::hardware::onnx_plugin_ep_available());
#endif
    std::cout << "DAK native hardware adapter contract tests passed\n";
    return 0;
}