#include "native_hardware.hpp"
#include "device_change_policy.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <cwctype>
#include <cctype>
#include <limits>
#include <cstdint>
#include <filesystem>
#include <sstream>
#include <utility>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <setupapi.h>
#include <cfgmgr32.h>
#include <shellapi.h>
#include <dinput.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <dxgi1_4.h>
#include <xinput.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include <propvarutil.h>
#include <ksmedia.h>
#include <wrl/client.h>
#endif

#ifdef DAK_HAS_ONNXRUNTIME
#include <onnxruntime_cxx_api.h>
#endif
#ifdef DAK_HAS_ONNXRUNTIME_DML
#include <dml_provider_factory.h>
#endif

namespace dak::hardware {
namespace {

#ifdef _WIN32

std::string utf8(const std::wstring& value)
{
    if (value.empty()) return {};
    const int length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        value.data(), static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
    if (length <= 0) return {};
    std::string result(static_cast<std::size_t>(length), '\0');
    if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), length, nullptr, nullptr) != length)
        return {};
    return result;
}

std::wstring wide(const std::string& value)
{
    if (value.empty()) return {};
    const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (length <= 0) return {};
    std::wstring result(static_cast<std::size_t>(length), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), length) != length)
        return {};
    return result;
}

std::wstring device_property(HDEVINFO set, SP_DEVINFO_DATA& device, DWORD property)
{
    DWORD type = 0;
    DWORD bytes = 0;
    SetupDiGetDeviceRegistryPropertyW(set, &device, property, &type, nullptr, 0, &bytes);
    if (bytes == 0 || bytes > 64u * 1024u) return {};
    std::vector<BYTE> buffer(bytes + sizeof(wchar_t), 0);
    if (!SetupDiGetDeviceRegistryPropertyW(set, &device, property, &type,
        buffer.data(), bytes, &bytes)) return {};
    if (type != REG_SZ && type != REG_EXPAND_SZ) return {};
    return std::wstring(reinterpret_cast<const wchar_t*>(buffer.data()));
}

bool controller_description(const std::wstring& description)
{
    std::wstring value = description;
    std::transform(value.begin(), value.end(), value.begin(), ::towlower);
    return value.find(L"controller") != std::wstring::npos ||
           value.find(L"gamepad") != std::wstring::npos ||
           value.find(L"xbox") != std::wstring::npos ||
           value.find(L"wireless controller") != std::wstring::npos ||
           value.find(L"dualshock") != std::wstring::npos ||
           value.find(L"dualsense") != std::wstring::npos;
}

bool starts_with(const std::wstring& value, const wchar_t* prefix)
{
    const std::wstring expected(prefix);
    return value.size() >= expected.size() &&
        std::equal(expected.begin(), expected.end(), value.begin());
}

bool safe_driver_class(const std::wstring& device_class,
                       const std::wstring& description,
                       const std::wstring& instance_id)
{
    std::wstring normalized_class = device_class;
    std::wstring normalized_description = description;
    std::wstring normalized_instance = instance_id;
    const auto lowercase = [](std::wstring& value) {
        std::transform(value.begin(), value.end(), value.begin(), ::towlower);
    };
    lowercase(normalized_class);
    lowercase(normalized_description);
    lowercase(normalized_instance);

    if (normalized_class == L"hidclass") {
        const bool critical_input =
            normalized_description.find(L"keyboard") != std::wstring::npos ||
            normalized_description.find(L"mouse") != std::wstring::npos ||
            normalized_description.find(L"consumer control") != std::wstring::npos ||
            normalized_description.find(L"system control") != std::wstring::npos;
        return !critical_input && controller_description(description);
    }
    if (normalized_class == L"media")
        return starts_with(normalized_instance, L"usb\\vid_") &&
            normalized_description.find(L"usb audio") != std::wstring::npos;
    if (normalized_class == L"image") {
        const bool camera = normalized_description.find(L"camera") != std::wstring::npos ||
            normalized_description.find(L"webcam") != std::wstring::npos;
        return camera && starts_with(normalized_instance, L"usb\\vid_");
    }
    if (normalized_class == L"bluetooth") {
        const bool controller = controller_description(description);
        const bool external_controller =
            starts_with(normalized_instance, L"bthenum\\") ||
            starts_with(normalized_instance, L"bthledevice\\");
        return controller && external_controller;
    }
    return false;
}

bool is_elevated_admin()
{
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return false;
    TOKEN_ELEVATION elevation{};
    DWORD returned = 0;
    const bool elevated = GetTokenInformation(token, TokenElevation, &elevation,
        sizeof(elevation), &returned) != FALSE && elevation.TokenIsElevated != 0;
    CloseHandle(token);
    return elevated;
}


struct NvmlUtilization {
    unsigned int gpu = 0;
    unsigned int memory = 0;
};

struct NvmlMemory {
    unsigned long long total = 0;
    unsigned long long free = 0;
    unsigned long long used = 0;
};

class NvmlApi final {
public:
    using Init = int (*)();
    using Shutdown = int (*)();
    using GetCount = int (*)(unsigned int*);
    using GetHandle = int (*)(unsigned int, void**);
    using GetName = int (*)(void*, char*, unsigned int);
    using GetUtilization = int (*)(void*, NvmlUtilization*);
    using GetMemoryInfo = int (*)(void*, NvmlMemory*);
    using GetTemperature = int (*)(void*, unsigned int, unsigned int*);
    using GetClockInfo = int (*)(void*, unsigned int, unsigned int*);
    using GetPowerUsage = int (*)(void*, unsigned int*);

    HMODULE library = nullptr;
    Shutdown shutdown = nullptr;
    GetCount get_count = nullptr;
    GetHandle get_handle = nullptr;
    GetName get_name = nullptr;
    GetUtilization get_utilization = nullptr;
    GetMemoryInfo get_memory_info = nullptr;
    GetTemperature get_temperature = nullptr;
    GetClockInfo get_clock_info = nullptr;
    GetPowerUsage get_power_usage = nullptr;
    bool initialized = false;

    NvmlApi()
    {
        constexpr DWORD load_flags =
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS;
        wchar_t system_directory[MAX_PATH]{};
        const UINT system_length = GetSystemDirectoryW(system_directory, MAX_PATH);
        if (system_length > 0 && system_length < static_cast<UINT>(MAX_PATH)) {
            std::wstring candidate(system_directory, system_length);
            candidate += L"\\nvml.dll";
            library = LoadLibraryExW(candidate.c_str(), nullptr, load_flags);
        }
        if (!library) {
            wchar_t program_files[1024]{};
            const DWORD length = GetEnvironmentVariableW(
                L"ProgramW6432", program_files,
                static_cast<DWORD>(sizeof(program_files) / sizeof(program_files[0])));
            if (length > 0 && length < static_cast<DWORD>(sizeof(program_files) / sizeof(program_files[0]))) {
                std::wstring candidate(program_files, length);
                candidate += L"\\NVIDIA Corporation\\NVSMI\\nvml.dll";
                library = LoadLibraryExW(candidate.c_str(), nullptr, load_flags);
            }
        }
        if (!library) return;

        const auto symbol = [this](const char* name) {
            return GetProcAddress(library, name);
        };
        Init init = reinterpret_cast<Init>(symbol("nvmlInit_v2"));
        if (!init) init = reinterpret_cast<Init>(symbol("nvmlInit"));
        shutdown = reinterpret_cast<Shutdown>(symbol("nvmlShutdown"));
        get_count = reinterpret_cast<GetCount>(symbol("nvmlDeviceGetCount_v2"));
        if (!get_count) get_count = reinterpret_cast<GetCount>(symbol("nvmlDeviceGetCount"));
        get_handle = reinterpret_cast<GetHandle>(symbol("nvmlDeviceGetHandleByIndex_v2"));
        if (!get_handle) get_handle = reinterpret_cast<GetHandle>(symbol("nvmlDeviceGetHandleByIndex"));
        get_name = reinterpret_cast<GetName>(symbol("nvmlDeviceGetName"));
        get_utilization = reinterpret_cast<GetUtilization>(symbol("nvmlDeviceGetUtilizationRates"));
        get_memory_info = reinterpret_cast<GetMemoryInfo>(symbol("nvmlDeviceGetMemoryInfo"));
        get_temperature = reinterpret_cast<GetTemperature>(symbol("nvmlDeviceGetTemperature"));
        get_clock_info = reinterpret_cast<GetClockInfo>(symbol("nvmlDeviceGetClockInfo"));
        get_power_usage = reinterpret_cast<GetPowerUsage>(symbol("nvmlDeviceGetPowerUsage"));
        if (!init || !get_count || !get_handle || init() != 0) return;
        initialized = true;
    }

    ~NvmlApi()
    {
        if (initialized && shutdown) shutdown();
        if (library) FreeLibrary(library);
    }

    bool sample(std::vector<ComputeAdapterSample>& adapters)
    {
        if (!initialized) return false;
        unsigned int count = 0;
        if (get_count(&count) != 0 || count == 0) return false;
        count = std::min(count, 32u);
        bool any_sensor = false;
        for (unsigned int index = 0; index < count; ++index) {
            void* device = nullptr;
            if (get_handle(index, &device) != 0 || !device) continue;

            char name_buffer[256]{};
            if (!get_name || get_name(device, name_buffer, static_cast<unsigned int>(sizeof(name_buffer))) != 0)
                continue;
            ComputeAdapterSample* row = find_adapter(adapters, name_buffer);
            if (!row) {
                if (adapters.size() >= 32u) continue;
                ComputeAdapterSample extra;
                extra.name = name_buffer;
                adapters.push_back(std::move(extra));
                row = &adapters.back();
            }
            bool sampled = false;

            if (get_utilization) {
                NvmlUtilization utilization{};
                if (get_utilization(device, &utilization) == 0) {
                    row->nvml_gpu_utilization_percent =
                        std::clamp(static_cast<double>(utilization.gpu), 0.0, 100.0);
                    row->nvml_memory_utilization_percent =
                        std::clamp(static_cast<double>(utilization.memory), 0.0, 100.0);
                    row->nvml_gpu_utilization_available = true;
                    row->nvml_memory_utilization_available = true;
                    sampled = true;
                }
            }
            if (get_memory_info) {
                NvmlMemory memory{};
                if (get_memory_info(device, &memory) == 0 && memory.total > 0ULL) {
                    row->nvml_memory_total_bytes = memory.total;
                    row->nvml_memory_used_bytes = memory.used;
                    row->nvml_memory_available = true;
                    sampled = true;
                }
            }
            if (get_temperature) {
                unsigned int temperature = 0;
                if (get_temperature(device, 0u, &temperature) == 0 && temperature <= 150u) {
                    row->nvml_temperature_celsius = temperature;
                    row->nvml_temperature_available = true;
                    sampled = true;
                }
            }
            if (get_power_usage) {
                unsigned int power = 0;
                if (get_power_usage(device, &power) == 0) {
                    row->nvml_power_milliwatts = power;
                    row->nvml_power_available = true;
                    sampled = true;
                }
            }
            if (get_clock_info) {
                unsigned int clock = 0;
                if (get_clock_info(device, 0u, &clock) == 0 && clock <= 10000u) {
                    row->nvml_graphics_clock_mhz = clock;
                    row->nvml_graphics_clock_available = true;
                    sampled = true;
                }
                clock = 0;
                if (get_clock_info(device, 2u, &clock) == 0 && clock <= 10000u) {
                    row->nvml_memory_clock_mhz = clock;
                    row->nvml_memory_clock_available = true;
                    sampled = true;
                }
            }
            row->nvml_available = sampled;
            any_sensor = any_sensor || sampled;
        }
        return any_sensor;
    }

private:
    static std::string normalized_name(const std::string& value)
    {
        std::string result;
        result.reserve(value.size());
        for (unsigned char character : value) {
            if (std::isalnum(character))
                result.push_back(static_cast<char>(std::tolower(character)));
        }
        return result;
    }

    static ComputeAdapterSample* find_adapter(
        std::vector<ComputeAdapterSample>& adapters,
        const std::string& name)
    {
        const std::string wanted = normalized_name(name);
        if (wanted.empty()) return nullptr;
        for (auto& adapter : adapters) {
            const std::string candidate = normalized_name(adapter.name);
            if (candidate == wanted ||
                (std::min(candidate.size(), wanted.size()) >= 12u &&
                 (candidate.find(wanted) != std::string::npos ||
                  wanted.find(candidate) != std::string::npos)))
                return &adapter;
        }
        return nullptr;
    }
};

NvmlApi& nvml_api()
{
    static NvmlApi api;
    return api;
}

struct PdhCounter {
    PDH_HQUERY query = nullptr;
    PDH_HCOUNTER counter = nullptr;
    bool initialized = false;
    bool available = false;

    explicit PdhCounter(const wchar_t* path)
    {
        if (PdhOpenQueryW(nullptr, 0, &query) != ERROR_SUCCESS) return;
        if (PdhAddEnglishCounterW(query, path, 0, &counter) != ERROR_SUCCESS) return;
        if (PdhCollectQueryData(query) != ERROR_SUCCESS) return;
        initialized = true;
        available = true;
    }

    ~PdhCounter()
    {
        if (query) PdhCloseQuery(query);
    }

    double sample(const std::wstring& required_instance_text = {})
    {
        if (!available || !initialized) return -1.0;
        if (PdhCollectQueryData(query) != ERROR_SUCCESS) return -1.0;
        DWORD bytes = 0;
        DWORD items = 0;
        PDH_STATUS status = PdhGetFormattedCounterArrayW(counter, PDH_FMT_DOUBLE,
            &bytes, &items, nullptr);
        if (status != PDH_MORE_DATA || bytes == 0 || bytes > 4u * 1024u * 1024u)
            return -1.0;
        std::vector<BYTE> buffer(bytes);
        auto* values = reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(buffer.data());
        status = PdhGetFormattedCounterArrayW(counter, PDH_FMT_DOUBLE,
            &bytes, &items, values);
        if (status != ERROR_SUCCESS || items == 0) return -1.0;
        std::wstring filter = required_instance_text;
        std::transform(filter.begin(), filter.end(), filter.begin(), ::towlower);
        double maximum = -1.0;
        for (DWORD i = 0; i < items; ++i) {
            if (values[i].FmtValue.CStatus != ERROR_SUCCESS) continue;
            if (!filter.empty()) {
                std::wstring instance = values[i].szName != nullptr ? values[i].szName : L"";
                std::transform(instance.begin(), instance.end(), instance.begin(), ::towlower);
                if (instance.find(filter) == std::wstring::npos) continue;
            }
            if (std::isfinite(values[i].FmtValue.doubleValue))
                maximum = std::max(maximum, values[i].FmtValue.doubleValue);
        }
        return maximum < 0.0 ? -1.0 : std::clamp(maximum, 0.0, 100.0);
    }
};

struct PdhState {
    PdhCounter gpu{L"\\GPU Engine(*)\\Utilization Percentage"};
    PdhCounter npu{L"\\NPU Engine(*)\\Utilization Percentage"};
};

PdhState& pdh_state()
{
    static PdhState state;
    return state;
}

struct ComInit {
    HRESULT result;
    ComInit() : result(CoInitializeEx(nullptr, COINIT_MULTITHREADED)) {}
    ~ComInit() { if (SUCCEEDED(result)) CoUninitialize(); }
    bool usable() const { return SUCCEEDED(result) || result == RPC_E_CHANGED_MODE; }
};

struct DirectInputDevice {
    IDirectInputDevice8W* device = nullptr;
    std::wstring name;
    bool acquired = false;
};

struct DirectInputState {
    ComInit com;
    IDirectInput8W* api = nullptr;
    std::vector<DirectInputDevice> devices;
    bool initialized = false;
    ULONGLONG next_refresh_ms = 0;

    static BOOL CALLBACK enumerate(const DIDEVICEINSTANCEW* instance, VOID* context)
    {
        auto* self = static_cast<DirectInputState*>(context);
        if (!self || !instance || self->devices.size() >= 32) return DIENUM_STOP;
        IDirectInputDevice8W* device = nullptr;
        if (FAILED(self->api->CreateDevice(instance->guidInstance, &device, nullptr)) || !device)
            return DIENUM_CONTINUE;
        if (FAILED(device->SetDataFormat(&c_dfDIJoystick2)) ||
            FAILED(device->SetCooperativeLevel(GetDesktopWindow(), DISCL_BACKGROUND | DISCL_NONEXCLUSIVE))) {
            device->Release();
            return DIENUM_CONTINUE;
        }
        const HRESULT acquired = device->Acquire();
        self->devices.push_back({device, instance->tszProductName,
            SUCCEEDED(acquired) || acquired == S_FALSE});
        return DIENUM_CONTINUE;
    }

    void clear_devices()
    {
        for (auto& item : devices) {
            if (!item.device) continue;
            if (item.acquired) item.device->Unacquire();
            item.device->Release();
        }
        devices.clear();
    }

    void refresh_if_due()
    {
        if (!api) return;
        const ULONGLONG now = GetTickCount64();
        if (initialized && now < next_refresh_ms) return;
        clear_devices();
        const HRESULT status = api->EnumDevices(DI8DEVCLASS_GAMECTRL,
            &DirectInputState::enumerate, this, DIEDFL_ATTACHEDONLY);
        initialized = SUCCEEDED(status);
        next_refresh_ms = now + 2000u;
    }

    DirectInputState()
    {
        if (!com.usable()) return;
        if (FAILED(DirectInput8Create(GetModuleHandleW(nullptr), DIRECTINPUT_VERSION,
            IID_IDirectInput8W, reinterpret_cast<void**>(&api), nullptr)) || !api)
            return;
        refresh_if_due();
    }

    ~DirectInputState()
    {
        clear_devices();
        if (api) api->Release();
    }
};

DirectInputState& direct_input()
{
    static DirectInputState state;
    return state;
}

struct XInputApi {
    HMODULE module = nullptr;
    using GetState = DWORD (WINAPI*)(DWORD, XINPUT_STATE*);
    using SetState = DWORD (WINAPI*)(DWORD, XINPUT_VIBRATION*);
    GetState get_state = nullptr;
    SetState set_state = nullptr;

    XInputApi()
    {
        const wchar_t* names[] = {L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll"};
        for (const auto* name : names) {
            module = LoadLibraryW(name);
            if (module) break;
        }
        if (!module) return;
        get_state = reinterpret_cast<GetState>(GetProcAddress(module, "XInputGetState"));
        set_state = reinterpret_cast<SetState>(GetProcAddress(module, "XInputSetState"));
    }

    ~XInputApi() { if (module) FreeLibrary(module); }
};

XInputApi& xinput()
{
    static XInputApi api;
    return api;
}

std::string endpoint_friendly_name(IMMDevice* device)
{
    IPropertyStore* properties = nullptr;
    if (FAILED(device->OpenPropertyStore(STGM_READ, &properties)) || !properties) return {};
    PROPVARIANT value;
    PropVariantInit(&value);
    std::string name;
    if (SUCCEEDED(properties->GetValue(PKEY_Device_FriendlyName, &value)) && value.vt == VT_LPWSTR && value.pwszVal)
        name = utf8(value.pwszVal);
    PropVariantClear(&value);
    properties->Release();
    return name;
}

OperationResult render_pcm_on_endpoint(const std::wstring& endpoint_id,
                                       std::uint32_t source_rate,
                                       std::uint16_t source_channels,
                                       const std::vector<float>& samples)
{
    if (source_rate < 8000u || source_rate > 192000u || source_channels == 0u || source_channels > 8u)
        return {false, "Audio PCM must use 8–192 kHz and 1–8 channels."};
    if (samples.empty() || samples.size() % source_channels != 0u || samples.size() > 15360000u)
        return {false, "Audio PCM must contain complete frames and stay within the 10-second safety limit."};
    if (std::any_of(samples.begin(), samples.end(), [](float value) { return !std::isfinite(value); }))
        return {false, "Audio PCM contains a non-finite sample."};

    ComInit com;
    if (!com.usable()) return {false, "COM initialization failed."};
    IMMDeviceEnumerator* enumerator = nullptr;
    HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
        __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&enumerator));
    if (FAILED(hr) || !enumerator) return {false, "Windows audio endpoint service is unavailable."};
    IMMDevice* device = nullptr;
    hr = enumerator->GetDevice(endpoint_id.c_str(), &device);
    enumerator->Release();
    if (FAILED(hr) || !device) return {false, "Selected audio endpoint is no longer available."};

    IAudioClient* client = nullptr;
    hr = device->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&client));
    device->Release();
    if (FAILED(hr) || !client) return {false, "Could not activate the selected audio endpoint."};

    WAVEFORMATEX* format = nullptr;
    hr = client->GetMixFormat(&format);
    if (FAILED(hr) || !format) { client->Release(); return {false, "Could not read the endpoint mix format."}; }

    const bool extensible = format->wFormatTag == WAVE_FORMAT_EXTENSIBLE &&
        format->cbSize >= sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX);
    GUID subformat = GUID_NULL;
    if (extensible) subformat = reinterpret_cast<WAVEFORMATEXTENSIBLE*>(format)->SubFormat;
    const bool is_float = format->wFormatTag == WAVE_FORMAT_IEEE_FLOAT ||
        (extensible && IsEqualGUID(subformat, KSDATAFORMAT_SUBTYPE_IEEE_FLOAT));
    const bool is_pcm = format->wFormatTag == WAVE_FORMAT_PCM ||
        (extensible && IsEqualGUID(subformat, KSDATAFORMAT_SUBTYPE_PCM));
    const std::uint16_t bits = format->wBitsPerSample;
    const std::size_t bytes_per_sample = (bits + 7u) / 8u;
    const std::uint16_t output_channels = format->nChannels;
    const std::uint32_t output_rate = format->nSamplesPerSec;
    const bool format_supported = output_channels > 0 && output_channels <= 8 &&
        output_rate >= 8000u && ((is_float && bits == 32u) ||
        (is_pcm && (bits == 16u || bits == 24u || bits == 32u)));
    if (!format_supported || bytes_per_sample == 0u || format->nBlockAlign != output_channels * bytes_per_sample) {
        CoTaskMemFree(format); client->Release();
        return {false, "The selected endpoint exposes an unsupported WASAPI mix format."};
    }

    const std::size_t input_frames = samples.size() / source_channels;
    const long double frame_ratio = static_cast<long double>(output_rate) / source_rate;
    const std::size_t output_frames = static_cast<std::size_t>(
        std::ceil(static_cast<long double>(input_frames) * frame_ratio));
    if (output_frames == 0u || output_frames > 1920000u) {
        CoTaskMemFree(format); client->Release();
        return {false, "Resampled audio exceeds the 10-second output limit."};
    }

    const REFERENCE_TIME requested_buffer = static_cast<REFERENCE_TIME>(
        std::min<long double>(100000000.0L,
            std::max<long double>(1000000.0L,
                static_cast<long double>(output_frames) * 10000000.0L / output_rate + 500000.0L)));
    hr = client->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_NOPERSIST,
        requested_buffer, 0, format, nullptr);
    if (FAILED(hr)) {
        CoTaskMemFree(format); client->Release();
        return {false, "The endpoint rejected a shared-mode WASAPI stream."};
    }
    UINT32 buffer_frames = 0;
    hr = client->GetBufferSize(&buffer_frames);
    if (FAILED(hr) || output_frames > buffer_frames) {
        CoTaskMemFree(format); client->Release();
        return {false, "The audio endpoint buffer is smaller than the requested PCM block."};
    }
    IAudioRenderClient* render = nullptr;
    hr = client->GetService(__uuidof(IAudioRenderClient), reinterpret_cast<void**>(&render));
    BYTE* data = nullptr;
    if (SUCCEEDED(hr)) hr = render->GetBuffer(static_cast<UINT32>(output_frames), &data);
    if (FAILED(hr) || !data) {
        if (render) render->Release();
        CoTaskMemFree(format); client->Release();
        return {false, "Could not acquire the WASAPI render buffer."};
    }

    for (std::size_t frame = 0; frame < output_frames; ++frame) {
        const long double source_position = static_cast<long double>(frame) * source_rate / output_rate;
        const std::size_t source_first = std::min(static_cast<std::size_t>(source_position), input_frames - 1u);
        const std::size_t source_second = std::min(source_first + 1u, input_frames - 1u);
        const double blend = static_cast<double>(source_position - source_first);
        for (std::uint16_t channel = 0; channel < output_channels; ++channel) {
            float sample = 0.0f;
            if (source_channels == 1u) {
                const double a = samples[source_first];
                const double b = samples[source_second];
                sample = static_cast<float>(a + (b - a) * blend);
            } else if (channel < source_channels) {
                const double a = samples[source_first * source_channels + channel];
                const double b = samples[source_second * source_channels + channel];
                sample = static_cast<float>(a + (b - a) * blend);
            }
            const double clipped = std::clamp(static_cast<double>(sample), -1.0, 1.0);
            BYTE* target = data + (frame * output_channels + channel) * bytes_per_sample;
            if (is_float) {
                const float value = static_cast<float>(clipped);
                std::memcpy(target, &value, sizeof(value));
            } else if (bits == 16u) {
                const auto value = static_cast<std::int16_t>(std::lrint(clipped * 32767.0));
                std::memcpy(target, &value, sizeof(value));
            } else if (bits == 24u) {
                const auto value = static_cast<std::int32_t>(std::llround(clipped * 8388607.0));
                target[0] = static_cast<BYTE>(value & 0xff);
                target[1] = static_cast<BYTE>((value >> 8) & 0xff);
                target[2] = static_cast<BYTE>((value >> 16) & 0xff);
            } else {
                const auto value = static_cast<std::int32_t>(std::llround(clipped * 2147483647.0));
                std::memcpy(target, &value, sizeof(value));
            }
        }
    }

    hr = render->ReleaseBuffer(static_cast<UINT32>(output_frames), 0);
    bool started = false;
    if (SUCCEEDED(hr)) {
        hr = client->Start();
        started = SUCCEEDED(hr);
    }
    if (started) {
        const DWORD duration_ms = static_cast<DWORD>(std::ceil(
            static_cast<double>(output_frames) * 1000.0 / output_rate));
        Sleep(std::min<DWORD>(duration_ms + 30u, 10030u));
        client->Stop();
    }
    render->Release();
    CoTaskMemFree(format);
    client->Release();
    return SUCCEEDED(hr) ? OperationResult{true, "PCM block rendered to the selected WASAPI endpoint."}
                         : OperationResult{false, "WASAPI could not start the selected endpoint stream."};
}

OperationResult play_tone_on_endpoint(const std::wstring& endpoint_id)
{
    constexpr std::uint32_t sample_rate = 48000u;
    constexpr std::size_t frames = 9600u;
    std::vector<float> samples(frames);
    for (std::size_t frame = 0; frame < frames; ++frame) {
        samples[frame] = static_cast<float>(std::sin(2.0 * 3.14159265358979323846 *
            440.0 * static_cast<double>(frame) / sample_rate) * 0.08);
    }
    return render_pcm_on_endpoint(endpoint_id, sample_rate, 1u, samples);
}

#endif // _WIN32

} // namespace

ComputeSample sample_compute_devices()
{
    ComputeSample sample;
#ifdef _WIN32
    sample.supported = true;
    auto& counters = pdh_state();
    sample.gpu_engine_percent = counters.gpu.sample();
    sample.npu_engine_percent = counters.gpu.sample(L"engtype_npu");
    if (sample.npu_engine_percent < 0.0)
        sample.npu_engine_percent = counters.npu.sample();
    sample.gpu_counter_available = sample.gpu_engine_percent >= 0.0;
    sample.npu_counter_available = sample.npu_engine_percent >= 0.0;

    Microsoft::WRL::ComPtr<IDXGIFactory1> factory;
    if (SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) {
        for (UINT index = 0; ; ++index) {
            Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
            if (factory->EnumAdapters1(index, &adapter) == DXGI_ERROR_NOT_FOUND) break;
            DXGI_ADAPTER_DESC1 description{};
            if (FAILED(adapter->GetDesc1(&description)) || (description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) continue;
            ComputeAdapterSample adapter_sample;
            adapter_sample.name = utf8(description.Description);
            Microsoft::WRL::ComPtr<IDXGIAdapter3> adapter3;
            if (SUCCEEDED(adapter.As(&adapter3))) {
                DXGI_QUERY_VIDEO_MEMORY_INFO local{};
                DXGI_QUERY_VIDEO_MEMORY_INFO shared{};
                if (SUCCEEDED(adapter3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &local))) {
                    adapter_sample.local_process_bytes = local.CurrentUsage;
                    adapter_sample.local_budget_bytes = local.Budget;
                    adapter_sample.local_memory_available = true;
                }
                if (SUCCEEDED(adapter3->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL, &shared))) {
                    adapter_sample.shared_process_bytes = shared.CurrentUsage;
                    adapter_sample.shared_budget_bytes = shared.Budget;
                    adapter_sample.shared_memory_available = true;
                }
            }
            if (sample.adapter_name.empty()) {
                sample.adapter_name = adapter_sample.name;
                sample.dedicated_video_bytes = adapter_sample.local_process_bytes;
                sample.dedicated_video_budget_bytes = adapter_sample.local_budget_bytes;
                sample.shared_video_bytes = adapter_sample.shared_process_bytes;
            }
            sample.adapters.push_back(std::move(adapter_sample));
            if (sample.adapters.size() >= 32u) break;
        }
    }
    sample.nvml_available = nvml_api().sample(sample.adapters);
    if (!sample.gpu_counter_available && sample.dedicated_video_budget_bytes == 0)
        sample.detail = "Windows GPU engine counters and DXGI adapter telemetry are unavailable.";
    if (!sample.npu_counter_available) {
        if (!sample.detail.empty()) sample.detail += " ";
        sample.detail += "No NPU engine counter is exposed by the current Windows build/driver; NPU utilization is unknown, not zero.";
    }
    if (!sample.nvml_available) {
        if (!sample.detail.empty()) sample.detail += " ";
        sample.detail += "Optional NVIDIA NVML telemetry is unavailable; DXGI/PDH readings remain active where supported.";
    }
#else
    sample.detail = "Live GPU/NPU monitoring is currently implemented through Windows DXGI/PDH adapters.";
#endif
    return sample;
}

std::vector<DriverDevice> list_manageable_drivers()
{
    std::vector<DriverDevice> result;
#ifdef _WIN32
    HDEVINFO set = SetupDiGetClassDevsW(nullptr, nullptr, nullptr, DIGCF_PRESENT | DIGCF_ALLCLASSES);
    if (set == INVALID_HANDLE_VALUE) return result;
    const bool elevated = is_elevated_admin();
    for (DWORD index = 0; index < 4096; ++index) {
        SP_DEVINFO_DATA device{};
        device.cbSize = sizeof(device);
        if (!SetupDiEnumDeviceInfo(set, index, &device)) break;
        const auto description = device_property(set, device, SPDRP_DEVICEDESC);
        const auto device_class = device_property(set, device, SPDRP_CLASS);
        /* Class policy is evaluated after the instance ID is resolved by SetupAPI. */
        std::vector<wchar_t> id(2048, L'\0');
        if (!SetupDiGetDeviceInstanceIdW(set, &device, id.data(), static_cast<DWORD>(id.size()), nullptr)) continue;
        if (!safe_driver_class(device_class, description, id.data())) continue;
        DriverDevice row;
        row.instance_id = utf8(id.data());
        row.description = utf8(description);
        row.manufacturer = utf8(device_property(set, device, SPDRP_MFG));
        row.device_class = utf8(device_class);
        row.driver_service = utf8(device_property(set, device, SPDRP_SERVICE));
        ULONG status = 0, problem = 0;
        if (CM_Get_DevNode_Status(&status, &problem, device.DevInst, 0) == CR_SUCCESS) {
            row.started = (status & DN_STARTED) != 0;
            row.has_problem = (status & DN_HAS_PROBLEM) != 0 || problem != 0;
        }
        row.state_change_allowed = dak_device_change_available(
            1, row.instance_id.empty() ? 0 : 1, elevated ? 1 : 0) != 0;
        HKEY driver_key = SetupDiOpenDevRegKey(set, &device, DICS_FLAG_GLOBAL, 0, DIREG_DRV, KEY_READ);
        if (driver_key != INVALID_HANDLE_VALUE) {
            wchar_t version[128]{};
            DWORD type = 0, bytes = sizeof(version);
            if (RegQueryValueExW(driver_key, L"DriverVersion", nullptr, &type,
                reinterpret_cast<BYTE*>(version), &bytes) == ERROR_SUCCESS && type == REG_SZ)
                row.driver_version = utf8(version);
            RegCloseKey(driver_key);
        }
        result.push_back(std::move(row));
        if (result.size() >= 512) break;
    }
    SetupDiDestroyDeviceInfoList(set);
#endif
    return result;
}

OperationResult set_driver_device_enabled(const std::string& instance_id,
                                         bool enabled,
                                         bool operator_confirmed)
{
    if (instance_id.empty()) return {false, "A device instance ID is required."};
    if (!operator_confirmed) return {false, "The device state change was not confirmed."};
#ifdef _WIN32
    const dak_device_change_denial admission = dak_device_change_check(
        1, 1, is_elevated_admin() ? 1 : 0, 1);
    if (admission == DAK_DEVICE_CHANGE_DENY_NOT_ELEVATED)
        return {false, "Changing device state requires an elevated administrator session."};
    if (admission != DAK_DEVICE_CHANGE_ALLOW)
        return {false, "The device change request was rejected by the admission policy."};
    auto wanted = wide(instance_id);
    HDEVINFO set = SetupDiGetClassDevsW(nullptr, nullptr, nullptr, DIGCF_PRESENT | DIGCF_ALLCLASSES);
    if (set == INVALID_HANDLE_VALUE) return {false, "Windows Device Manager enumeration failed."};
    OperationResult result{false, "The selected device was not found or is outside the safe device classes."};
    for (DWORD index = 0; index < 4096; ++index) {
        SP_DEVINFO_DATA device{};
        device.cbSize = sizeof(device);
        if (!SetupDiEnumDeviceInfo(set, index, &device)) break;
        std::vector<wchar_t> id(2048, L'\0');
        if (!SetupDiGetDeviceInstanceIdW(set, &device, id.data(), static_cast<DWORD>(id.size()), nullptr)) continue;
        if (wanted != id.data()) continue;
        const auto description = device_property(set, device, SPDRP_DEVICEDESC);
        const auto device_class = device_property(set, device, SPDRP_CLASS);
        if (!safe_driver_class(device_class, description, id.data())) break;
        SP_PROPCHANGE_PARAMS parameters{};
        parameters.ClassInstallHeader.cbSize = sizeof(SP_CLASSINSTALL_HEADER);
        parameters.ClassInstallHeader.InstallFunction = DIF_PROPERTYCHANGE;
        parameters.StateChange = enabled ? DICS_ENABLE : DICS_DISABLE;
        parameters.Scope = DICS_FLAG_CONFIGSPECIFIC;
        parameters.HwProfile = 0;
        if (!SetupDiSetClassInstallParamsW(set, &device, &parameters.ClassInstallHeader, sizeof(parameters))) {
            result.message = "Windows could not stage the device state change.";
            break;
        }
        if (!SetupDiCallClassInstaller(DIF_PROPERTYCHANGE, set, &device)) {
            result.message = "Windows rejected the device state change. The driver package was not modified.";
            break;
        }
        result = {true, enabled ? "Device enable request completed." : "Device disable request completed."};
        break;
    }
    SetupDiDestroyDeviceInfoList(set);
    return result;
#else
    (void)enabled;
    return {false, "Device state management is only available through the Windows SetupAPI adapter."};
#endif
}

std::vector<GamepadState> read_gamepads()
{
    std::vector<GamepadState> result;
#ifdef _WIN32
    auto& api = xinput();
    if (api.get_state) {
        for (DWORD index = 0; index < XUSER_MAX_COUNT; ++index) {
            XINPUT_STATE state{};
            GamepadState row;
            row.index = index;
            row.name = "XInput controller " + std::to_string(index + 1);
            row.provider = "XInput";
            row.supports_vibration = api.set_state != nullptr;
            if (api.get_state(index, &state) == ERROR_SUCCESS) {
                row.connected = true;
                row.buttons = state.Gamepad.wButtons;
                row.left_trigger = state.Gamepad.bLeftTrigger;
                row.right_trigger = state.Gamepad.bRightTrigger;
                row.left_x = state.Gamepad.sThumbLX;
                row.left_y = state.Gamepad.sThumbLY;
                row.right_x = state.Gamepad.sThumbRX;
                row.right_y = state.Gamepad.sThumbRY;
            }
            result.push_back(row);
        }
    }
    auto& direct = direct_input();
    direct.refresh_if_due();
    for (std::size_t index = 0; index < direct.devices.size(); ++index) {
        auto& item = direct.devices[index];
        if (!item.device) continue;
        DIJOYSTATE2 state{};
        HRESULT status = item.device->GetDeviceState(sizeof(state), &state);
        if (status == DIERR_INPUTLOST || status == DIERR_NOTACQUIRED) {
            status = item.device->Acquire();
            item.acquired = SUCCEEDED(status) || status == S_FALSE;
            if (SUCCEEDED(status)) status = item.device->GetDeviceState(sizeof(state), &state);
        }
        GamepadState row;
        row.index = static_cast<unsigned>(4 + index);
        row.name = utf8(item.name);
        row.provider = "DirectInput";
        if (SUCCEEDED(status)) {
            row.connected = true;
            for (unsigned button = 0; button < 16; ++button) {
                if ((state.rgbButtons[button] & 0x80u) != 0u)
                    row.buttons = static_cast<std::uint16_t>(row.buttons | (1u << button));
            }
            row.left_x = static_cast<std::int16_t>(std::clamp<LONG>(state.lX, -32768, 32767));
            row.left_y = static_cast<std::int16_t>(std::clamp<LONG>(state.lY, -32768, 32767));
            row.right_x = static_cast<std::int16_t>(std::clamp<LONG>(state.lRx, -32768, 32767));
            row.right_y = static_cast<std::int16_t>(std::clamp<LONG>(state.lRy, -32768, 32767));
            const auto trigger = [](LONG value) {
                const double normalized = std::clamp((static_cast<double>(value) + 32768.0) / 65535.0, 0.0, 1.0);
                return static_cast<std::uint8_t>(normalized * 255.0);
            };
            row.left_trigger = trigger(state.lZ);
            row.right_trigger = trigger(state.lRz);
        }
        result.push_back(std::move(row));
    }
#endif
    return result;
}

OperationResult set_gamepad_vibration(unsigned index, std::uint16_t left_motor,
                                      std::uint16_t right_motor,
                                      bool operator_confirmed)
{
    if (index >= 4) return {false, "Vibration is available only for XInput controller slots 0–3. DirectInput devices are read-only in this build."};
    if (!operator_confirmed) return {false, "Controller vibration was not confirmed."};
#ifdef _WIN32
    auto& api = xinput();
    if (!api.set_state) return {false, "No compatible XInput runtime is available."};
    XINPUT_VIBRATION vibration{};
    vibration.wLeftMotorSpeed = left_motor;
    vibration.wRightMotorSpeed = right_motor;
    const DWORD status = api.set_state(index, &vibration);
    return status == ERROR_SUCCESS ? OperationResult{true, "Controller vibration command completed."}
                                   : OperationResult{false, "The selected XInput controller is not connected."};
#else
    (void)left_motor; (void)right_motor;
    return {false, "Gamepad hardware access is only available through the Windows XInput adapter."};
#endif
}

std::vector<AudioEndpoint> list_audio_endpoints()
{
    std::vector<AudioEndpoint> result;
#ifdef _WIN32
    ComInit com;
    if (!com.usable()) return result;
    IMMDeviceEnumerator* enumerator = nullptr;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
        __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&enumerator))) || !enumerator)
        return result;
    IMMDevice* default_device = nullptr;
    std::wstring default_id;
    if (SUCCEEDED(enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &default_device)) && default_device) {
        LPWSTR id = nullptr;
        if (SUCCEEDED(default_device->GetId(&id)) && id) { default_id = id; CoTaskMemFree(id); }
        default_device->Release();
    }
    IMMDeviceCollection* collection = nullptr;
    if (SUCCEEDED(enumerator->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &collection)) && collection) {
        UINT count = 0;
        collection->GetCount(&count);
        for (UINT index = 0; index < count && index < 128; ++index) {
            IMMDevice* device = nullptr;
            if (FAILED(collection->Item(index, &device)) || !device) continue;
            LPWSTR id = nullptr;
            if (SUCCEEDED(device->GetId(&id)) && id) {
                DWORD state = 0;
                device->GetState(&state);
                AudioEndpoint row;
                row.id = utf8(id);
                row.name = endpoint_friendly_name(device);
                row.is_default = default_id == id;
                row.active = (state & DEVICE_STATE_ACTIVE) != 0;
                result.push_back(std::move(row));
                CoTaskMemFree(id);
            }
            device->Release();
        }
        collection->Release();
    }
    enumerator->Release();
#endif
    return result;
}

OperationResult route_audio_pcm_to_endpoint(const std::string& endpoint_id,
                                            std::uint32_t sample_rate,
                                            std::uint16_t channels,
                                            const std::vector<float>& interleaved_samples,
                                            bool operator_confirmed)
{
    if (endpoint_id.empty()) return {false, "Choose an audio output endpoint first."};
    if (!operator_confirmed) return {false, "Audio routing was not confirmed."};
#ifdef _WIN32
    return render_pcm_on_endpoint(wide(endpoint_id), sample_rate, channels, interleaved_samples);
#else
    (void)sample_rate; (void)channels; (void)interleaved_samples;
    return {false, "Audio endpoint routing is only available through the Windows WASAPI adapter."};
#endif
}

OperationResult play_audio_test_tone(const std::string& endpoint_id, bool operator_confirmed)
{
    if (endpoint_id.empty()) return {false, "Choose an audio output endpoint first."};
    if (!operator_confirmed) return {false, "Audio test playback was not confirmed."};
#ifdef _WIN32
    return play_tone_on_endpoint(wide(endpoint_id));
#else
    return {false, "Audio endpoint routing is only available through the Windows WASAPI adapter."};
#endif
}

bool onnx_runtime_available()
{
#ifdef DAK_HAS_ONNXRUNTIME
    return true;
#else
    return false;
#endif
}

bool onnx_directml_available()
{
#ifdef DAK_HAS_ONNXRUNTIME_DML
    return true;
#else
    return false;
#endif
}

bool onnx_plugin_ep_available()
{
#ifdef DAK_HAS_ORT_PLUGIN_EP
    return true;
#else
    return false;
#endif
}

std::string onnx_runtime_version()
{
#ifdef DAK_HAS_ONNXRUNTIME
    return OrtGetApiBase()->GetVersionString();
#else
    return {};
#endif
}

InferenceResult run_onnx_model(const std::filesystem::path& model_path,
                               const std::vector<TensorInput>& inputs,
                               const std::string& execution_provider,
                               const std::filesystem::path& provider_library_path)
{
    InferenceResult result;
    result.provider = execution_provider;
#ifdef DAK_HAS_ONNXRUNTIME
    result.runtime_available = true;
    if (model_path.empty() || inputs.empty()) { result.error = "A model file and at least one input tensor are required."; return result; }
    std::error_code file_error;
    if (!std::filesystem::is_regular_file(model_path, file_error) || file_error) {
        result.error = "The selected model path is not a regular file.";
        return result;
    }
    const auto model_bytes = std::filesystem::file_size(model_path, file_error);
    if (file_error || model_bytes == 0 || model_bytes > (512ULL * 1024ULL * 1024ULL)) {
        result.error = "ONNX model file must be between 1 byte and 512 MiB.";
        return result;
    }
    const bool plugin_provider = execution_provider == "plugin-gpu" ||
        execution_provider == "plugin-npu" || execution_provider == "plugin-auto";
    if (execution_provider != "cpu" && execution_provider != "directml" && !plugin_provider) {
        result.error = "Unknown execution provider. Supported providers: cpu, directml, plugin-gpu, plugin-npu, plugin-auto.";
        return result;
    }
#ifndef DAK_HAS_ORT_PLUGIN_EP
    if (plugin_provider) {
        result.error = "ONNX Runtime plugin execution providers require ORT 1.24+ and DAK_ENABLE_ORT_PLUGIN_EP=ON.";
        return result;
    }
#else
    if (plugin_provider && provider_library_path.empty()) {
        result.error = "Choose the trusted ONNX Runtime execution-provider library before requesting plugin inference.";
        return result;
    }
    if (plugin_provider) {
        std::error_code provider_error;
        if (std::filesystem::is_symlink(provider_library_path, provider_error) || provider_error ||
            !std::filesystem::is_regular_file(provider_library_path, provider_error) || provider_error) {
            result.error = "Execution-provider library must be a regular, non-symlink file.";
            return result;
        }
        const auto provider_bytes = std::filesystem::file_size(provider_library_path, provider_error);
        if (provider_error || provider_bytes == 0 || provider_bytes > (512ULL * 1024ULL * 1024ULL)) {
            result.error = "Execution-provider library must be between 1 byte and 512 MiB.";
            return result;
        }
    }
#endif
#ifndef DAK_HAS_ONNXRUNTIME_DML
    if (execution_provider == "directml") {
        result.error = "DirectML execution provider is not linked in this build.";
        return result;
    }
#endif
#ifndef _WIN32
    if (execution_provider == "directml") {
        result.error = "DirectML inference is available only on Windows.";
        return result;
    }
#endif
    try {
        Ort::Env environment(ORT_LOGGING_LEVEL_WARNING, "DAK.NativeInference");
#ifdef DAK_HAS_ORT_PLUGIN_EP
        if (plugin_provider) {
#ifdef _WIN32
            environment.RegisterExecutionProviderLibrary("dak-native-hardware-ep", provider_library_path.c_str());
#else
            const auto provider_path = provider_library_path.string();
            environment.RegisterExecutionProviderLibrary("dak-native-hardware-ep", provider_path.c_str());
#endif
        }
#endif
        Ort::SessionOptions options;
        options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
        options.SetExecutionMode(ExecutionMode::ORT_SEQUENTIAL);
        options.DisableMemPattern();
#ifdef DAK_HAS_ONNXRUNTIME_DML
        if (execution_provider == "directml") {
            OrtStatus* status = OrtSessionOptionsAppendExecutionProvider_DML(options, 0);
            if (status != nullptr) {
                result.error = Ort::GetApi().GetErrorMessage(status);
                Ort::GetApi().ReleaseStatus(status);
                return result;
            }
        }
#endif
#ifdef DAK_HAS_ORT_PLUGIN_EP
        if (execution_provider == "plugin-gpu")
            options.SetEpSelectionPolicy(OrtExecutionProviderDevicePolicy::PREFER_GPU);
        else if (execution_provider == "plugin-npu")
            options.SetEpSelectionPolicy(OrtExecutionProviderDevicePolicy::PREFER_NPU);
        else if (execution_provider == "plugin-auto")
            options.SetEpSelectionPolicy(OrtExecutionProviderDevicePolicy::MAX_EFFICIENCY);
#endif
        options.SetIntraOpNumThreads(0);
#ifdef _WIN32
        Ort::Session session(environment, model_path.c_str(), options);
#else
        Ort::Session session(environment, model_path.string().c_str(), options);
#endif
        Ort::AllocatorWithDefaultOptions allocator;
        const std::size_t input_count = session.GetInputCount();
        if (inputs.size() != input_count) {
            result.error = "Input tensor count does not match the ONNX model signature.";
            return result;
        }
        std::vector<std::string> input_names_storage;
        std::vector<const char*> input_names;
        std::vector<Ort::Value> input_values;
        std::vector<std::vector<float>> float_buffers;
        std::vector<std::vector<double>> double_buffers;
        std::vector<std::vector<std::int64_t>> int64_buffers;
        std::vector<std::vector<std::int32_t>> int32_buffers;
        std::vector<std::vector<std::uint8_t>> uint8_buffers;
        input_names_storage.reserve(input_count);
        input_values.reserve(input_count);
        for (std::size_t i = 0; i < input_count; ++i) {
            auto name = session.GetInputNameAllocated(i, allocator);
            input_names_storage.emplace_back(name.get());
            const auto found = std::find_if(inputs.begin(), inputs.end(), [&](const TensorInput& item) {
                return item.name == input_names_storage.back();
            });
            if (found == inputs.end()) { result.error = "Missing input tensor: " + input_names_storage.back(); return result; }
            if (found->shape.empty() || found->values.empty()) { result.error = "Input shape and values must be non-empty: " + found->name; return result; }
            std::uint64_t element_count = 1;
            for (const auto dimension : found->shape) {
                if (dimension <= 0 || static_cast<std::uint64_t>(dimension) > 1000000u ||
                    element_count > 1000000u / static_cast<std::uint64_t>(dimension)) {
                    result.error = "Dynamic, zero, or oversized input dimensions must be resolved before inference.";
                    return result;
                }
                element_count *= static_cast<std::uint64_t>(dimension);
            }
            if (element_count != found->values.size()) { result.error = "Input element count does not match its shape: " + found->name; return result; }
            const auto expected = session.GetInputTypeInfo(i).GetTensorTypeAndShapeInfo().GetElementType();
            const auto memory = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
            if (found->element_type == "float32" && expected == ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT) {
                float_buffers.emplace_back(); auto& buffer = float_buffers.back();
                buffer.reserve(found->values.size());
                for (double value : found->values) {
                    if (!std::isfinite(value) || std::abs(value) > std::numeric_limits<float>::max()) {
                        result.error = "float32 input contains a non-finite or out-of-range value: " + found->name; return result;
                    }
                    buffer.push_back(static_cast<float>(value));
                }
                input_values.push_back(Ort::Value::CreateTensor<float>(memory, buffer.data(), buffer.size(), found->shape.data(), found->shape.size()));
            } else if (found->element_type == "float64" && expected == ONNX_TENSOR_ELEMENT_DATA_TYPE_DOUBLE) {
                if (std::any_of(found->values.begin(), found->values.end(), [](double value) { return !std::isfinite(value); })) {
                    result.error = "float64 input contains a non-finite value: " + found->name; return result;
                }
                double_buffers.push_back(found->values); auto& buffer = double_buffers.back();
                input_values.push_back(Ort::Value::CreateTensor<double>(memory, buffer.data(), buffer.size(), found->shape.data(), found->shape.size()));
            } else if (found->element_type == "int64" && expected == ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64) {
                int64_buffers.emplace_back(); auto& buffer = int64_buffers.back();
                buffer.reserve(found->values.size());
                for (double value : found->values) {
                    if (!std::isfinite(value) || std::floor(value) != value ||
                        value < static_cast<double>(std::numeric_limits<std::int64_t>::min()) ||
                        value >= static_cast<double>(std::numeric_limits<std::int64_t>::max())) {
                        result.error = "int64 input contains a non-integral or out-of-range value: " + found->name; return result;
                    }
                    buffer.push_back(static_cast<std::int64_t>(value));
                }
                input_values.push_back(Ort::Value::CreateTensor<std::int64_t>(memory, buffer.data(), buffer.size(), found->shape.data(), found->shape.size()));
            } else if (found->element_type == "int32" && expected == ONNX_TENSOR_ELEMENT_DATA_TYPE_INT32) {
                int32_buffers.emplace_back(); auto& buffer = int32_buffers.back();
                buffer.reserve(found->values.size());
                for (double value : found->values) {
                    if (!std::isfinite(value) || std::floor(value) != value ||
                        value < std::numeric_limits<std::int32_t>::min() ||
                        value > std::numeric_limits<std::int32_t>::max()) {
                        result.error = "int32 input contains a non-integral or out-of-range value: " + found->name; return result;
                    }
                    buffer.push_back(static_cast<std::int32_t>(value));
                }
                input_values.push_back(Ort::Value::CreateTensor<std::int32_t>(memory, buffer.data(), buffer.size(), found->shape.data(), found->shape.size()));
            } else if (found->element_type == "uint8" && expected == ONNX_TENSOR_ELEMENT_DATA_TYPE_UINT8) {
                uint8_buffers.emplace_back(); auto& buffer = uint8_buffers.back();
                buffer.reserve(found->values.size());
                for (double value : found->values) {
                    if (!std::isfinite(value) || std::floor(value) != value || value < 0.0 || value > 255.0) {
                        result.error = "uint8 input contains a non-integral or out-of-range value: " + found->name; return result;
                    }
                    buffer.push_back(static_cast<std::uint8_t>(value));
                }
                input_values.push_back(Ort::Value::CreateTensor<std::uint8_t>(memory, buffer.data(), buffer.size(), found->shape.data(), found->shape.size()));
            } else {
                result.error = "Input element type does not match the ONNX tensor type: " + found->name;
                return result;
            }
        }
        for (const auto& input : inputs) {
            if (std::find(input_names_storage.begin(), input_names_storage.end(), input.name) == input_names_storage.end()) {
                result.error = "Unknown input tensor: " + input.name;
                return result;
            }
        }
        for (const auto& name : input_names_storage) input_names.push_back(name.c_str());
        const std::size_t output_count = session.GetOutputCount();
        std::vector<std::string> output_names_storage;
        std::vector<const char*> output_names;
        output_names_storage.reserve(output_count); output_names.reserve(output_count);
        for (std::size_t i = 0; i < output_count; ++i) {
            auto name = session.GetOutputNameAllocated(i, allocator);
            output_names_storage.emplace_back(name.get());
        }
        for (const auto& name : output_names_storage) output_names.push_back(name.c_str());
        auto outputs = session.Run(Ort::RunOptions{nullptr}, input_names.data(), input_values.data(), input_values.size(), output_names.data(), output_names.size());
        for (std::size_t i = 0; i < outputs.size(); ++i) {
            if (!outputs[i].IsTensor()) { result.error = "Only tensor outputs are supported by the native panel."; return result; }
            auto info = outputs[i].GetTensorTypeAndShapeInfo();
            const auto type = info.GetElementType();
            TensorOutput output;
            output.name = output_names_storage[i];
            output.shape = info.GetShape();
            const auto count = info.GetElementCount();
            if (count > 1000000u) { result.error = "Output tensor exceeds the one-million-element UI safety limit."; return result; }
            output.values.reserve(count);
            if (type == ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT) { output.element_type="float32"; const float* data=outputs[i].GetTensorData<float>(); for(std::size_t j=0;j<count;++j) output.values.push_back(data[j]); }
            else if (type == ONNX_TENSOR_ELEMENT_DATA_TYPE_DOUBLE) { output.element_type="float64"; const double* data=outputs[i].GetTensorData<double>(); output.values.assign(data,data+count); }
            else if (type == ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64) { output.element_type="int64"; const std::int64_t* data=outputs[i].GetTensorData<std::int64_t>(); for(std::size_t j=0;j<count;++j) output.values.push_back(static_cast<double>(data[j])); }
            else if (type == ONNX_TENSOR_ELEMENT_DATA_TYPE_INT32) { output.element_type="int32"; const std::int32_t* data=outputs[i].GetTensorData<std::int32_t>(); for(std::size_t j=0;j<count;++j) output.values.push_back(data[j]); }
            else if (type == ONNX_TENSOR_ELEMENT_DATA_TYPE_UINT8) { output.element_type="uint8"; const std::uint8_t* data=outputs[i].GetTensorData<std::uint8_t>(); for(std::size_t j=0;j<count;++j) output.values.push_back(data[j]); }
            else { result.error = "Unsupported ONNX output element type."; return result; }
            result.outputs.push_back(std::move(output));
        }
        result.provider = execution_provider;
        result.succeeded = true;
    } catch (const Ort::Exception& error) {
        result.error = error.what();
    } catch (const std::exception& error) {
        result.error = error.what();
    }
#else
    (void)model_path; (void)inputs; (void)provider_library_path;
    result.error = "ONNX Runtime is not linked into this build. Configure DAK_ENABLE_ONNXRUNTIME=ON and provide the ONNX Runtime C++ package.";
#endif
    return result;
}

} // namespace dak::hardware