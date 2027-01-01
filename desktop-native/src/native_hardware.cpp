#include "native_hardware.hpp"
#include "device_change_policy.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <cmath>
#include <cstring>
#include <cwctype>
#include <cctype>
#include <limits>
#include <iterator>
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
#include <newdev.h>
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

std::uint16_t wav_u16(const std::uint8_t *bytes)
{
    return static_cast<std::uint16_t>(bytes[0]) |
        static_cast<std::uint16_t>(static_cast<std::uint16_t>(bytes[1]) << 8u);
}

std::uint32_t wav_u32(const std::uint8_t *bytes)
{
    return static_cast<std::uint32_t>(bytes[0]) |
        (static_cast<std::uint32_t>(bytes[1]) << 8u) |
        (static_cast<std::uint32_t>(bytes[2]) << 16u) |
        (static_cast<std::uint32_t>(bytes[3]) << 24u);
}

struct ParsedWave {
    bool succeeded = false;
    std::uint32_t sample_rate = 0;
    std::uint16_t channels = 0;
    std::vector<float> samples;
    std::string error;
};

ParsedWave load_wave_file(const std::filesystem::path& path)
{
    ParsedWave result;
    if (path.empty()) {
        result.error = "Choose a WAV file first.";
        return result;
    }
    std::error_code file_error;
    if (std::filesystem::is_symlink(path, file_error) || file_error ||
        !std::filesystem::is_regular_file(path, file_error) || file_error) {
        result.error = "The WAV path must be an existing regular non-symlink file.";
        return result;
    }
    constexpr std::uint64_t maximum_file_bytes = 64u * 1024u * 1024u;
    const auto file_bytes = std::filesystem::file_size(path, file_error);
    if (file_error || file_bytes < 44u || file_bytes > maximum_file_bytes) {
        result.error = "WAV files must be between 44 bytes and 64 MiB.";
        return result;
    }

    std::ifstream stream(path, std::ios::binary);
    std::array<std::uint8_t, 12> container{};
    if (!stream.read(reinterpret_cast<char *>(container.data()),
                     static_cast<std::streamsize>(container.size())) ||
        std::memcmp(container.data(), "RIFF", 4u) != 0 ||
        std::memcmp(container.data() + 8u, "WAVE", 4u) != 0) {
        result.error = "The selected file is not a RIFF/WAVE container.";
        return result;
    }

    std::vector<std::uint8_t> format;
    std::vector<std::uint8_t> audio;
    while (stream && static_cast<std::uint64_t>(stream.tellg()) + 8u <= file_bytes) {
        std::array<std::uint8_t, 8> chunk_header{};
        if (!stream.read(reinterpret_cast<char *>(chunk_header.data()),
                         static_cast<std::streamsize>(chunk_header.size()))) break;
        const std::uint32_t chunk_bytes = wav_u32(chunk_header.data() + 4u);
        const std::uint64_t position = static_cast<std::uint64_t>(stream.tellg());
        const std::uint64_t padded_bytes = static_cast<std::uint64_t>(chunk_bytes) +
            static_cast<std::uint64_t>(chunk_bytes & 1u);
        if (position > file_bytes || padded_bytes > file_bytes - position) {
            result.error = "The WAV file contains a truncated chunk.";
            return result;
        }
        if (std::memcmp(chunk_header.data(), "fmt ", 4u) == 0) {
            if (chunk_bytes < 16u || chunk_bytes > 4096u) {
                result.error = "The WAV format chunk has an unsupported size.";
                return result;
            }
            format.resize(chunk_bytes);
            if (!stream.read(reinterpret_cast<char *>(format.data()),
                             static_cast<std::streamsize>(format.size()))) {
                result.error = "Could not read the WAV format chunk.";
                return result;
            }
        } else if (std::memcmp(chunk_header.data(), "data", 4u) == 0 && audio.empty()) {
            if (chunk_bytes == 0u) {
                result.error = "The WAV data chunk is empty.";
                return result;
            }
            audio.resize(chunk_bytes);
            if (!stream.read(reinterpret_cast<char *>(audio.data()),
                             static_cast<std::streamsize>(audio.size()))) {
                result.error = "Could not read the WAV audio samples.";
                return result;
            }
        } else {
            stream.seekg(static_cast<std::streamoff>(chunk_bytes), std::ios::cur);
            if (!stream) {
                result.error = "Could not skip an unsupported WAV chunk.";
                return result;
            }
        }
        if ((chunk_bytes & 1u) != 0u) stream.seekg(1, std::ios::cur);
    }

    if (format.size() < 16u || audio.empty()) {
        result.error = "The WAV file must contain a format chunk and an audio data chunk.";
        return result;
    }

    std::uint16_t encoding = wav_u16(format.data());
    const std::uint16_t channels = wav_u16(format.data() + 2u);
    const std::uint32_t sample_rate = wav_u32(format.data() + 4u);
    const std::uint32_t byte_rate = wav_u32(format.data() + 8u);
    const std::uint16_t block_align = wav_u16(format.data() + 12u);
    const std::uint16_t bits_per_sample = wav_u16(format.data() + 14u);

    if (encoding == 0xfffeu) {
        static constexpr std::array<std::uint8_t, 12> guid_tail{
            0x00u, 0x00u, 0x10u, 0x00u, 0x80u, 0x00u,
            0x00u, 0xaau, 0x00u, 0x38u, 0x9bu, 0x71u
        };
        if (format.size() < 40u || wav_u16(format.data() + 16u) < 22u ||
            !std::equal(guid_tail.begin(), guid_tail.end(), format.begin() + 28)) {
            result.error = "Only standard PCM/IEEE-float WAVE_FORMAT_EXTENSIBLE subformats are supported.";
            return result;
        }
        const std::uint32_t subformat = wav_u32(format.data() + 24u);
        if (subformat == 1u) encoding = 1u;
        else if (subformat == 3u) encoding = 3u;
        else {
            result.error = "The extensible WAV subformat is not PCM or IEEE float.";
            return result;
        }
    }

    if (channels == 0u || channels > 8u || sample_rate < 8000u ||
        sample_rate > 192000u) {
        result.error = "WAV format must use 1–8 channels and 8–192 kHz.";
        return result;
    }
    const bool pcm = encoding == 1u &&
        (bits_per_sample == 8u || bits_per_sample == 16u ||
         bits_per_sample == 24u || bits_per_sample == 32u);
    const bool ieee_float = encoding == 3u && bits_per_sample == 32u;
    const std::uint16_t bytes_per_sample = static_cast<std::uint16_t>(bits_per_sample / 8u);
    const std::uint32_t expected_block = static_cast<std::uint32_t>(channels) * bytes_per_sample;
    if ((!pcm && !ieee_float) || bytes_per_sample == 0u ||
        block_align != expected_block ||
        byte_rate != sample_rate * static_cast<std::uint32_t>(block_align) ||
        audio.size() % block_align != 0u) {
        result.error = "The WAV format or sample block alignment is unsupported.";
        return result;
    }

    const std::uint64_t frames = audio.size() / block_align;
    if (frames == 0u || frames > static_cast<std::uint64_t>(sample_rate) * 10u ||
        frames * channels > 15360000u) {
        result.error = "WAV playback is limited to ten seconds and 15.36 million samples.";
        return result;
    }

    result.sample_rate = sample_rate;
    result.channels = channels;
    result.samples.reserve(static_cast<std::size_t>(frames * channels));
    for (std::size_t offset = 0u; offset < audio.size(); offset += bytes_per_sample) {
        float sample = 0.0f;
        if (ieee_float) {
            const std::uint32_t bits = wav_u32(audio.data() + offset);
            std::memcpy(&sample, &bits, sizeof(sample));
            if (!std::isfinite(sample)) {
                result.samples.clear();
                result.error = "WAV audio contains a non-finite floating-point sample.";
                return result;
            }
        } else if (bits_per_sample == 8u) {
            sample = (static_cast<float>(audio[offset]) - 128.0f) / 128.0f;
        } else if (bits_per_sample == 16u) {
            const auto raw = wav_u16(audio.data() + offset);
            const auto value = static_cast<std::int16_t>(raw);
            sample = static_cast<float>(static_cast<double>(value) / 32768.0);
        } else if (bits_per_sample == 24u) {
            std::int32_t value = static_cast<std::int32_t>(audio[offset]) |
                (static_cast<std::int32_t>(audio[offset + 1u]) << 8u) |
                (static_cast<std::int32_t>(audio[offset + 2u]) << 16u);
            if ((value & 0x00800000) != 0) value |= static_cast<std::int32_t>(0xff000000u);
            sample = static_cast<float>(static_cast<double>(value) / 8388608.0);
        } else {
            const std::int32_t value = static_cast<std::int32_t>(
                wav_u32(audio.data() + offset));
            sample = static_cast<float>(static_cast<double>(value) / 2147483648.0);
        }
        result.samples.push_back(std::clamp(sample, -1.0f, 1.0f));
    }
    result.succeeded = true;
    return result;
}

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

OperationResult install_driver_package_for_device(
    const std::string& instance_id,
    const std::filesystem::path& inf_path,
    bool operator_confirmed)
{
    if (instance_id.empty()) return {false, "A device instance ID is required."};
    if (inf_path.empty()) return {false, "Choose a local driver INF package first."};
    if (!operator_confirmed) return {false, "Driver package installation was not confirmed."};
#ifdef _WIN32
    if (!is_elevated_admin())
        return {false, "Installing a driver requires an elevated administrator session."};

    std::error_code path_error;
    if (std::filesystem::is_symlink(inf_path, path_error) || path_error ||
        !std::filesystem::is_regular_file(inf_path, path_error) || path_error ||
        inf_path.extension() != ".inf") {
        return {false, "The driver package must be a regular, non-symlink .inf file."};
    }
    const auto inf_bytes = std::filesystem::file_size(inf_path, path_error);
    if (path_error || inf_bytes == 0u || inf_bytes > 16u * 1024u * 1024u)
        return {false, "The selected INF file must be between 1 byte and 16 MiB."};

    const auto absolute_inf = std::filesystem::absolute(inf_path, path_error);
    if (path_error) return {false, "Could not resolve the selected INF path."};
    const std::wstring inf_name = absolute_inf.wstring();
    const std::wstring wanted_id = wide(instance_id);
    if (wanted_id.empty()) return {false, "The device instance ID is not valid UTF-8."};

    HDEVINFO set = SetupDiGetClassDevsW(nullptr, nullptr, nullptr,
                                        DIGCF_PRESENT | DIGCF_ALLCLASSES);
    if (set == INVALID_HANDLE_VALUE)
        return {false, "Windows Device Manager enumeration failed."};

    OperationResult result{false,
        "The selected device was not found or is outside the safe device classes."};
    SP_DEVINFO_DATA selected{};
    selected.cbSize = sizeof(selected);
    bool found = false;
    for (DWORD index = 0u; index < 4096u; ++index) {
        SP_DEVINFO_DATA device{};
        device.cbSize = sizeof(device);
        if (!SetupDiEnumDeviceInfo(set, index, &device)) break;
        std::vector<wchar_t> id(2048u, L'\0');
        if (!SetupDiGetDeviceInstanceIdW(set, &device, id.data(),
                static_cast<DWORD>(id.size()), nullptr)) continue;
        if (wanted_id != id.data()) continue;
        if (!safe_driver_class(device_property(set, device, SPDRP_CLASS),
                               device_property(set, device, SPDRP_DEVICEDESC),
                               id.data())) {
            break;
        }
        selected = device;
        found = true;
        break;
    }
    if (!found) {
        SetupDiDestroyDeviceInfoList(set);
        return result;
    }

    wchar_t published_inf[MAX_PATH]{};
    DWORD published_length = 0u;
    if (!SetupCopyOEMInfW(inf_name.c_str(), nullptr, SPOST_PATH, 0u,
                          published_inf, static_cast<DWORD>(std::size(published_inf)),
                          &published_length, nullptr)) {
        const DWORD error = GetLastError();
        SetupDiDestroyDeviceInfoList(set);
        return {false, "Windows rejected or could not stage the driver package (error " +
            std::to_string(error) + "). Check package signature and catalog trust."};
    }

    if (!SetupDiBuildDriverInfoList(set, &selected, SPDIT_COMPATDRIVER)) {
        const DWORD error = GetLastError();
        SetupDiDestroyDeviceInfoList(set);
        return {false, "Windows could not build the compatible-driver list (error " +
            std::to_string(error) + "). The INF may remain staged in the Driver Store."};
    }

    std::wstring expected_inf = std::filesystem::path(published_inf).filename().wstring();
    std::transform(expected_inf.begin(), expected_inf.end(), expected_inf.begin(),
        [](wchar_t value) { return static_cast<wchar_t>(std::towlower(value)); });
    bool installed = false;
    std::string last_error = "The selected INF has no compatible driver for this device.";
    for (DWORD index = 0u; index < 1024u; ++index) {
        SP_DRVINFO_DATA_W driver{};
        driver.cbSize = sizeof(driver);
        if (!SetupDiEnumDriverInfoW(set, &selected, SPDIT_COMPATDRIVER,
                                    index, &driver)) break;

        DWORD required = 0u;
        SetLastError(ERROR_SUCCESS);
        (void)SetupDiGetDriverInfoDetailW(set, &selected, &driver, nullptr, 0u, &required);
        if (GetLastError() != ERROR_INSUFFICIENT_BUFFER ||
            required < sizeof(SP_DRVINFO_DETAIL_DATA_W) ||
            required > 1024u * 1024u) continue;

        std::vector<std::uint8_t> detail_bytes(required, 0u);
        auto* detail = reinterpret_cast<SP_DRVINFO_DETAIL_DATA_W*>(detail_bytes.data());
        detail->cbSize = sizeof(SP_DRVINFO_DETAIL_DATA_W);
        if (!SetupDiGetDriverInfoDetailW(set, &selected, &driver, detail,
                required, nullptr)) continue;

        std::wstring candidate_inf =
            std::filesystem::path(detail->InfFileName).filename().wstring();
        std::transform(candidate_inf.begin(), candidate_inf.end(), candidate_inf.begin(),
            [](wchar_t value) { return static_cast<wchar_t>(std::towlower(value)); });
        if (candidate_inf != expected_inf) continue;

        BOOL need_reboot = FALSE;
        if (!DiInstallDevice(nullptr, set, &selected, &driver, 0u, &need_reboot)) {
            last_error = "Windows rejected the selected driver for this device (error " +
                std::to_string(GetLastError()) + ").";
            break;
        }
        installed = true;
        result = {true,
            need_reboot != FALSE
                ? "The selected signed driver was installed. Windows requires a restart."
                : "The selected signed driver was installed for this device.",
            need_reboot != FALSE};
        break;
    }

    SetupDiDestroyDriverInfoList(set, &selected, SPDIT_COMPATDRIVER);
    SetupDiDestroyDeviceInfoList(set);
    if (!installed) result.message = last_error +
        " The INF was staged, but no device driver was forcibly selected or downgraded.";
    return result;
#else
    (void)instance_id;
    return {false, "Driver package installation is only available through the Windows SetupAPI adapter."};
#endif
}

OperationResult rollback_driver_for_device(const std::string& instance_id,
                                           bool operator_confirmed)
{
    if (instance_id.empty()) return {false, "A device instance ID is required."};
    if (!operator_confirmed) return {false, "Driver rollback was not confirmed."};
#ifdef _WIN32
    if (!is_elevated_admin())
        return {false, "Driver rollback requires an elevated administrator session."};
    const std::wstring wanted_id = wide(instance_id);
    if (wanted_id.empty()) return {false, "The device instance ID is not valid UTF-8."};
    HDEVINFO set = SetupDiGetClassDevsW(nullptr, nullptr, nullptr,
                                        DIGCF_PRESENT | DIGCF_ALLCLASSES);
    if (set == INVALID_HANDLE_VALUE)
        return {false, "Windows Device Manager enumeration failed."};

    OperationResult result{false, "The selected safe-class device was not found."};
    for (DWORD index = 0u; index < 4096u; ++index) {
        SP_DEVINFO_DATA device{};
        device.cbSize = sizeof(device);
        if (!SetupDiEnumDeviceInfo(set, index, &device)) break;
        std::vector<wchar_t> id(2048u, L'\0');
        if (!SetupDiGetDeviceInstanceIdW(set, &device, id.data(),
                static_cast<DWORD>(id.size()), nullptr)) continue;
        if (wanted_id != id.data()) continue;
        if (!safe_driver_class(device_property(set, device, SPDRP_CLASS),
                               device_property(set, device, SPDRP_DEVICEDESC),
                               id.data())) {
            break;
        }
        BOOL need_reboot = FALSE;
        if (DiRollbackDriver(set, &device, nullptr, ROLLBACK_FLAG_NO_UI,
                             &need_reboot)) {
            result = {true,
                need_reboot != FALSE
                    ? "Windows restored the previous driver. A restart is required."
                    : "Windows restored the previous driver.",
                need_reboot != FALSE};
        } else {
            const DWORD error = GetLastError();
            result = {false, error == ERROR_NO_MORE_ITEMS
                ? "Windows has no previous driver backup for this device."
                : "Windows could not roll back the device driver (error " +
                    std::to_string(error) + ")."};
        }
        break;
    }
    SetupDiDestroyDeviceInfoList(set);
    return result;
#else
    return {false, "Driver rollback is only available through the Windows SetupAPI adapter."};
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

OperationResult route_audio_wav_to_endpoint(const std::string& endpoint_id,
                                            const std::filesystem::path& wav_path,
                                            bool operator_confirmed)
{
    if (endpoint_id.empty()) return {false, "Choose an audio output endpoint first."};
    if (!operator_confirmed) return {false, "WAV audio routing was not confirmed."};
    const ParsedWave wave = load_wave_file(wav_path);
    if (!wave.succeeded) return {false, wave.error};
    return route_audio_pcm_to_endpoint(endpoint_id, wave.sample_rate,
                                       wave.channels, wave.samples, true);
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

#ifdef DAK_HAS_ONNXRUNTIME
namespace {

std::string onnx_element_type_name(ONNXTensorElementDataType type)
{
    switch (type) {
    case ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT: return "float32";
    case ONNX_TENSOR_ELEMENT_DATA_TYPE_DOUBLE: return "float64";
    case ONNX_TENSOR_ELEMENT_DATA_TYPE_INT64: return "int64";
    case ONNX_TENSOR_ELEMENT_DATA_TYPE_INT32: return "int32";
    case ONNX_TENSOR_ELEMENT_DATA_TYPE_UINT8: return "uint8";
    default: return "unsupported";
    }
}

} // namespace
#endif

ModelMetadata inspect_onnx_model(const std::filesystem::path& model_path)
{
    ModelMetadata result;
#ifdef DAK_HAS_ONNXRUNTIME
    result.runtime_available = true;
    result.runtime_version = OrtGetApiBase()->GetVersionString();
    if (model_path.empty()) {
        result.error = "Choose an ONNX model first.";
        return result;
    }
    std::error_code file_error;
    if (std::filesystem::is_symlink(model_path, file_error) || file_error ||
        !std::filesystem::is_regular_file(model_path, file_error) || file_error) {
        result.error = "The model must be an existing regular non-symlink file.";
        return result;
    }
    const auto model_bytes = std::filesystem::file_size(model_path, file_error);
    if (file_error || model_bytes == 0u || model_bytes > 512ULL * 1024ULL * 1024ULL) {
        result.error = "ONNX model file must be between 1 byte and 512 MiB.";
        return result;
    }
    try {
        Ort::Env environment(ORT_LOGGING_LEVEL_WARNING, "DAK.ModelInspection");
        Ort::SessionOptions options;
        options.SetExecutionMode(ExecutionMode::ORT_SEQUENTIAL);
        options.SetIntraOpNumThreads(1);
#ifdef _WIN32
        Ort::Session session(environment, model_path.c_str(), options);
#else
        Ort::Session session(environment, model_path.string().c_str(), options);
#endif
        if (session.GetInputCount() > 32u || session.GetOutputCount() > 32u) {
            result.error = "The ONNX model has more than 32 inputs or outputs.";
            return result;
        }
        Ort::AllocatorWithDefaultOptions allocator;
        for (std::size_t index = 0u; index < session.GetInputCount(); ++index) {
            auto name = session.GetInputNameAllocated(index, allocator);
            const auto info = session.GetInputTypeInfo(index).GetTensorTypeAndShapeInfo();
            TensorDescriptor tensor;
            tensor.name = name.get();
            tensor.element_type = onnx_element_type_name(info.GetElementType());
            tensor.shape = info.GetShape();
            if (tensor.shape.size() > 16u) {
                result.error = "The model input rank exceeds the 16-dimension safety limit.";
                return result;
            }
            result.inputs.push_back(std::move(tensor));
        }
        for (std::size_t index = 0u; index < session.GetOutputCount(); ++index) {
            auto name = session.GetOutputNameAllocated(index, allocator);
            const auto info = session.GetOutputTypeInfo(index).GetTensorTypeAndShapeInfo();
            TensorDescriptor tensor;
            tensor.name = name.get();
            tensor.element_type = onnx_element_type_name(info.GetElementType());
            tensor.shape = info.GetShape();
            if (tensor.shape.size() > 16u) {
                result.error = "The model output rank exceeds the 16-dimension safety limit.";
                return result;
            }
            result.outputs.push_back(std::move(tensor));
        }
        result.succeeded = true;
    } catch (const Ort::Exception& error) {
        result.error = error.what();
    } catch (const std::exception& error) {
        result.error = error.what();
    }
#else
    (void)model_path;
    result.error = "ONNX Runtime is not linked into this build. Configure DAK_ENABLE_ONNXRUNTIME=ON.";
#endif
    return result;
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
            const void* provider_api = nullptr;
            OrtStatus* status = Ort::GetApi().GetExecutionProviderApi(
                "DML", ORT_API_VERSION, &provider_api);
            if (status != nullptr) {
                result.error = Ort::GetApi().GetErrorMessage(status);
                Ort::GetApi().ReleaseStatus(status);
                return result;
            }
            const auto* dml_api =
                static_cast<const DakOrtDmlApiV1*>(provider_api);
            if (dml_api == nullptr ||
                dml_api->SessionOptionsAppendExecutionProvider_DML == nullptr) {
                result.error = "The linked ONNX Runtime does not expose its DirectML provider API.";
                return result;
            }
            status = dml_api->SessionOptionsAppendExecutionProvider_DML(options, 0);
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
            if (found->values.empty()) { result.error = "Input shape and values must be non-empty: " + found->name; return result; }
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