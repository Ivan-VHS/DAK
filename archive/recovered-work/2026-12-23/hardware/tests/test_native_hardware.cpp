#include "../mora/native/native_hardware.hpp"

#include <cassert>
#include <iostream>

int main()
{
    const auto compute = dak::hardware::sample_compute_devices();
#ifdef _WIN32
    assert(compute.supported);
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
    const auto inference = dak::hardware::run_onnx_model({}, {}, "cpu");
    assert(!inference.succeeded);
    assert(!inference.error.empty());
#ifndef DAK_HAS_ONNXRUNTIME
    assert(!dak::hardware::onnx_runtime_available());
    assert(!inference.runtime_available);
#else
    assert(dak::hardware::onnx_runtime_available());
    assert(inference.runtime_available);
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