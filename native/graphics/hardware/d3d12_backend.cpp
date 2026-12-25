#if defined(DAK_HAVE_D3D12)

#include "dak/graphics/hardware_backend.h"

#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d12.h>
#include <d3dcompiler.h>
#include <dxgi1_6.h>
#include <setupapi.h>
#include <devguid.h>
#include <wrl/client.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cwchar>
#include <string>
#include <vector>
#include <utility>

#ifndef DAK_D3D12_MATMUL_SHADER_PATH
#error "DAK_D3D12_MATMUL_SHADER_PATH must point to the HLSL compute shader"
#endif

using Microsoft::WRL::ComPtr;

namespace {

std::string wide_to_utf8(const wchar_t *value)
{
    if (value == nullptr || value[0] == L'\0') return {};
    const int required = WideCharToMultiByte(CP_UTF8, 0, value, -1, nullptr, 0, nullptr, nullptr);
    if (required <= 1) return {};
    std::string output(static_cast<size_t>(required), '\0');
    if (WideCharToMultiByte(CP_UTF8, 0, value, -1, output.data(), required, nullptr, nullptr) == 0) {
        return {};
    }
    output.pop_back();
    return output;
}

bool parse_hex_component(const std::wstring &value, const wchar_t *prefix, uint32_t *number)
{
    const size_t position = value.find(prefix);
    if (position == std::wstring::npos || number == nullptr) return false;
    const wchar_t *digits = value.c_str() + position + std::wcslen(prefix);
    wchar_t *end = nullptr;
    const unsigned long parsed = std::wcstoul(digits, &end, 16);
    if (end == digits || parsed > UINT32_MAX) return false;
    *number = static_cast<uint32_t>(parsed);
    return true;
}

bool find_pci_location(
    const DXGI_ADAPTER_DESC1 &adapter,
    uint32_t *bus, uint32_t *device, uint32_t *function)
{
    HDEVINFO devices = SetupDiGetClassDevsW(
        &GUID_DEVCLASS_DISPLAY, nullptr, nullptr, DIGCF_PRESENT);
    if (devices == INVALID_HANDLE_VALUE) return false;

    size_t matches = 0U;
    uint32_t found_bus = 0U;
    uint32_t found_device = 0U;
    uint32_t found_function = 0U;
    for (DWORD index = 0U;; ++index) {
        SP_DEVINFO_DATA item{};
        item.cbSize = sizeof(item);
        if (!SetupDiEnumDeviceInfo(devices, index, &item)) {
            if (GetLastError() == ERROR_NO_MORE_ITEMS) break;
            continue;
        }

        wchar_t hardware_ids[8192]{};
        DWORD required = 0U;
        if (!SetupDiGetDeviceRegistryPropertyW(
                devices, &item, SPDRP_HARDWAREID, nullptr,
                reinterpret_cast<PBYTE>(hardware_ids),
                static_cast<DWORD>(sizeof(hardware_ids)), &required)) {
            continue;
        }

        bool identity_matches = false;
        for (const wchar_t *cursor = hardware_ids;
             cursor != nullptr && *cursor != L'\0';
             cursor += std::wcslen(cursor) + 1U) {
            const std::wstring hardware_id(cursor);
            uint32_t vendor = 0U, product = 0U, subsystem = 0U, revision = 0U;
            if (parse_hex_component(hardware_id, L"VEN_", &vendor) &&
                parse_hex_component(hardware_id, L"DEV_", &product) &&
                parse_hex_component(hardware_id, L"SUBSYS_", &subsystem) &&
                parse_hex_component(hardware_id, L"REV_", &revision) &&
                vendor == adapter.VendorId && product == adapter.DeviceId &&
                subsystem == adapter.SubSysId && revision == adapter.Revision) {
                identity_matches = true;
                break;
            }
        }
        if (!identity_matches) continue;

        wchar_t location[512]{};
        if (!SetupDiGetDeviceRegistryPropertyW(
                devices, &item, SPDRP_LOCATION_INFORMATION, nullptr,
                reinterpret_cast<PBYTE>(location),
                static_cast<DWORD>(sizeof(location)), nullptr)) {
            continue;
        }
        unsigned int parsed_bus = 0U;
        unsigned int parsed_device = 0U;
        unsigned int parsed_function = 0U;
        if (std::swscanf(location, L"PCI bus %u, device %u, function %u",
                         &parsed_bus, &parsed_device, &parsed_function) == 3) {
            ++matches;
            found_bus = parsed_bus;
            found_device = parsed_device;
            found_function = parsed_function;
        }
    }

    SetupDiDestroyDeviceInfoList(devices);
    if (matches != 1U) return false;
    *bus = found_bus;
    *device = found_device;
    *function = found_function;
    return true;
}

bool adapter_supports_d3d12(IDXGIAdapter1 *adapter)
{
    return adapter != nullptr &&
        SUCCEEDED(D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_11_0,
                                    __uuidof(ID3D12Device), nullptr));
}

bool enumerate_adapters(
    std::vector<ComPtr<IDXGIAdapter1>> *adapters,
    ComPtr<IDXGIFactory6> *factory)
{
    if (adapters == nullptr || factory == nullptr) return false;
    if (FAILED(CreateDXGIFactory2(0U, IID_PPV_ARGS(factory.ReleaseAndGetAddressOf())))) {
        return false;
    }

    for (UINT index = 0U;; ++index) {
        ComPtr<IDXGIAdapter1> adapter;
        const HRESULT status = (*factory)->EnumAdapters1(index, adapter.GetAddressOf());
        if (status == DXGI_ERROR_NOT_FOUND) break;
        if (FAILED(status)) return false;
        adapters->push_back(std::move(adapter));
        if (adapters->size() >= DAK_HW_MAX_DEVICES) break;
    }
    return true;
}

void fill_adapter_info(
    IDXGIAdapter1 *adapter, uint32_t index, DakHwDeviceInfo *output)
{
    DXGI_ADAPTER_DESC1 description{};
    std::memset(output, 0, sizeof(*output));
    output->abi_version = DAK_HW_ABI_VERSION;
    output->struct_size = static_cast<uint32_t>(sizeof(*output));
    output->backend = DAK_HW_BACKEND_D3D12;
    output->device_index = index;

    if (FAILED(adapter->GetDesc1(&description))) return;
    output->vendor_id = description.VendorId;
    output->device_id = description.DeviceId;
    output->subsystem_id = description.SubSysId;
    output->revision = description.Revision;
    output->luid_low = description.AdapterLuid.LowPart;
    output->luid_high = description.AdapterLuid.HighPart;
    const std::string name = wide_to_utf8(description.Description);
    (void)std::strncpy(output->name, name.c_str(), sizeof(output->name) - 1U);
    if ((description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0U) {
        output->flags |= DAK_HW_DEVICE_SOFTWARE;
    } else {
        ComPtr<ID3D12Device> classification_device;
        if (SUCCEEDED(D3D12CreateDevice(
                adapter, D3D_FEATURE_LEVEL_11_0,
                IID_PPV_ARGS(classification_device.GetAddressOf())))) {
            D3D12_FEATURE_DATA_ARCHITECTURE architecture{};
            architecture.NodeIndex = 0U;
            if (SUCCEEDED(classification_device->CheckFeatureSupport(
                    D3D12_FEATURE_ARCHITECTURE,
                    &architecture, sizeof(architecture)))) {
                output->flags |= architecture.UMA != FALSE
                    ? DAK_HW_DEVICE_INTEGRATED : DAK_HW_DEVICE_DISCRETE;
            }
        }
    }

    output->device_local_memory_bytes = static_cast<uint64_t>(description.DedicatedVideoMemory);
    output->queue_capabilities =
        DAK_HW_QUEUE_GRAPHICS | DAK_HW_QUEUE_COMPUTE | DAK_HW_QUEUE_TRANSFER;
    /* D3D12 exposes logical queue classes, not a physical engine/family count. */
    output->queue_family_count = 3U;
    output->compute_queue_count = 1U;

    LARGE_INTEGER driver_version{};
    if (SUCCEEDED(adapter->CheckInterfaceSupport(__uuidof(IDXGIDevice), &driver_version))) {
        (void)std::snprintf(output->driver, sizeof(output->driver),
                            "DXGI driver %08x.%08x",
                            static_cast<uint32_t>(driver_version.HighPart),
                            static_cast<uint32_t>(driver_version.LowPart));
        output->driver_version = static_cast<uint32_t>(driver_version.LowPart);
    } else {
        (void)std::strncpy(output->driver, "Direct3D 12", sizeof(output->driver) - 1U);
    }

    uint32_t bus = 0U, device = 0U, function = 0U;
    if (find_pci_location(description, &bus, &device, &function)) {
        output->pci_bus = bus;
        output->pci_device = device;
        output->pci_function = function;
        output->flags |= DAK_HW_DEVICE_PCI_LOCATION_PARTIAL;
    }

    ComPtr<IDXGIAdapter3> adapter3;
    if (SUCCEEDED(adapter->QueryInterface(IID_PPV_ARGS(adapter3.GetAddressOf())))) {
        DXGI_QUERY_VIDEO_MEMORY_INFO memory_info{};
        if (SUCCEEDED(adapter3->QueryVideoMemoryInfo(
                0U, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &memory_info))) {
            output->local_memory_budget_bytes = memory_info.Budget;
            output->local_memory_usage_bytes = memory_info.CurrentUsage;
            output->flags |= DAK_HW_DEVICE_MEMORY_BUDGET_VALID;
        }
    }
}

bool create_buffer(
    ID3D12Device *device, uint64_t bytes, D3D12_HEAP_TYPE heap_type,
    D3D12_RESOURCE_STATES state, D3D12_RESOURCE_FLAGS flags,
    ComPtr<ID3D12Resource> *resource)
{
    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = heap_type;
    heap.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
    heap.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
    heap.CreationNodeMask = 1U;
    heap.VisibleNodeMask = 1U;

    D3D12_RESOURCE_DESC description{};
    description.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    description.Alignment = 0U;
    description.Width = bytes;
    description.Height = 1U;
    description.DepthOrArraySize = 1U;
    description.MipLevels = 1U;
    description.Format = DXGI_FORMAT_UNKNOWN;
    description.SampleDesc.Count = 1U;
    description.SampleDesc.Quality = 0U;
    description.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    description.Flags = flags;
    return SUCCEEDED(device->CreateCommittedResource(
        &heap, D3D12_HEAP_FLAG_NONE, &description, state, nullptr,
        IID_PPV_ARGS(resource->ReleaseAndGetAddressOf())));
}

void store_statistics(const std::vector<uint64_t> &times, DakHwMatmulResult *result)
{
    if (times.empty() || result == nullptr) return;
    std::vector<uint64_t> sorted = times;
    std::sort(sorted.begin(), sorted.end());
    uint64_t total = 0U;
    for (uint64_t value : times) total += value;
    result->minimum_kernel_time_ns = sorted.front();
    result->median_kernel_time_ns = sorted[sorted.size() / 2U];
    result->mean_kernel_time_ns = total / static_cast<uint64_t>(times.size());
    const double operations = static_cast<double>(result->operations);
    result->minimum_gflops = result->minimum_kernel_time_ns != 0U
        ? operations / static_cast<double>(result->minimum_kernel_time_ns) : 0.0;
    result->median_gflops = result->median_kernel_time_ns != 0U
        ? operations / static_cast<double>(result->median_kernel_time_ns) : 0.0;
    result->mean_gflops = result->mean_kernel_time_ns != 0U
        ? operations / static_cast<double>(result->mean_kernel_time_ns) : 0.0;
}

} // namespace

extern "C" DakHwStatus dak_hw_d3d12_enumerate(
    DakHwDeviceInfo *devices, size_t capacity, size_t *count)
{
    if (count == nullptr || (devices == nullptr && capacity != 0U)) {
        return DAK_HW_INVALID_ARGUMENT;
    }
    *count = 0U;

    std::vector<ComPtr<IDXGIAdapter1>> adapters;
    ComPtr<IDXGIFactory6> factory;
    if (!enumerate_adapters(&adapters, &factory)) return DAK_HW_DRIVER_ERROR;

    size_t written = 0U;
    for (size_t i = 0U; i < adapters.size(); ++i) {
        if (!adapter_supports_d3d12(adapters[i].Get())) continue;
        if (devices != nullptr) {
            if (written >= capacity) {
                *count = written + 1U;
                return DAK_HW_CAPACITY;
            }
            fill_adapter_info(adapters[i].Get(), static_cast<uint32_t>(written), &devices[written]);
        }
        ++written;
    }
    *count = written;
    return written == 0U ? DAK_HW_NO_DEVICE : DAK_HW_OK;
}

extern "C" DakHwStatus dak_hw_d3d12_matmul(
    uint32_t device_index,
    const DakHwMatmulRequest *request,
    const float *input_left,
    const float *input_right,
    float *output_data,
    DakHwMatmulResult *result)
{
    if (request == nullptr || input_left == nullptr || input_right == nullptr ||
        output_data == nullptr || result == nullptr) {
        return DAK_HW_INVALID_ARGUMENT;
    }

    const auto call_start = std::chrono::steady_clock::now();
    std::vector<ComPtr<IDXGIAdapter1>> adapters;
    ComPtr<IDXGIFactory6> factory;
    if (!enumerate_adapters(&adapters, &factory)) return DAK_HW_DRIVER_ERROR;

    ComPtr<IDXGIAdapter1> selected_adapter;
    uint32_t supported_index = 0U;
    for (const ComPtr<IDXGIAdapter1> &candidate : adapters) {
        if (!adapter_supports_d3d12(candidate.Get())) continue;
        if (supported_index == device_index) {
            selected_adapter = candidate;
            break;
        }
        ++supported_index;
    }
    if (selected_adapter == nullptr) return DAK_HW_NO_DEVICE;

    DXGI_ADAPTER_DESC1 adapter_description{};
    if (FAILED(selected_adapter->GetDesc1(&adapter_description))) {
        return DAK_HW_DRIVER_ERROR;
    }
    if ((adapter_description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0U &&
        request->allow_software_device == 0U) {
        return DAK_HW_UNSUPPORTED;
    }

    ComPtr<ID3D12Device> device;
    if (FAILED(D3D12CreateDevice(selected_adapter.Get(),
            D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(device.GetAddressOf())))) {
        return DAK_HW_UNSUPPORTED;
    }

    const uint64_t rows = request->rows;
    const uint64_t inner = request->inner;
    const uint64_t columns = request->columns;
    const uint64_t left_elements = rows * inner;
    const uint64_t right_elements = inner * columns;
    const uint64_t output_elements = rows * columns;
    const uint64_t left_bytes = left_elements * sizeof(float);
    const uint64_t right_bytes = right_elements * sizeof(float);
    const uint64_t output_bytes = output_elements * sizeof(float);

    const float *matrix_a = input_left;
    const float *matrix_b = input_right;
    float *matrix_c = output_data;

    ComPtr<ID3DBlob> shader;
    ComPtr<ID3DBlob> errors;
#ifdef DAK_D3D12_INSTALL_SHADER_PATH
    const wchar_t *shader_path = DAK_D3D12_MATMUL_SHADER_PATH;
    if (GetFileAttributesW(shader_path) == INVALID_FILE_ATTRIBUTES) {
        shader_path = DAK_D3D12_INSTALL_SHADER_PATH;
    }
#else
    const wchar_t *shader_path = DAK_D3D12_MATMUL_SHADER_PATH;
#endif
    const HRESULT compile_status = D3DCompileFromFile(
        shader_path, nullptr, D3D_COMPILE_STANDARD_FILE_INCLUDE,
        "main", "cs_5_0", D3DCOMPILE_ENABLE_STRICTNESS, 0U,
        shader.GetAddressOf(), errors.GetAddressOf());
    if (FAILED(compile_status) || shader == nullptr) return DAK_HW_DRIVER_ERROR;

    D3D12_ROOT_PARAMETER root_parameters[4]{};
    for (UINT i = 0U; i < 2U; ++i) {
        root_parameters[i].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV;
        root_parameters[i].Descriptor.ShaderRegister = i;
        root_parameters[i].Descriptor.RegisterSpace = 0U;
        root_parameters[i].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    }
    root_parameters[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
    root_parameters[2].Descriptor.ShaderRegister = 0U;
    root_parameters[2].Descriptor.RegisterSpace = 0U;
    root_parameters[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    root_parameters[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    root_parameters[3].Constants.ShaderRegister = 0U;
    root_parameters[3].Constants.RegisterSpace = 0U;
    root_parameters[3].Constants.Num32BitValues = 3U;
    root_parameters[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;

    D3D12_ROOT_SIGNATURE_DESC root_description{};
    root_description.NumParameters = 4U;
    root_description.pParameters = root_parameters;
    root_description.Flags = D3D12_ROOT_SIGNATURE_FLAG_NONE;
    ComPtr<ID3DBlob> signature_blob;
    ComPtr<ID3DBlob> signature_errors;
    if (FAILED(D3D12SerializeRootSignature(
            &root_description, D3D_ROOT_SIGNATURE_VERSION_1,
            signature_blob.GetAddressOf(), signature_errors.GetAddressOf()))) {
        return DAK_HW_DRIVER_ERROR;
    }
    ComPtr<ID3D12RootSignature> root_signature;
    if (FAILED(device->CreateRootSignature(
            0U, signature_blob->GetBufferPointer(), signature_blob->GetBufferSize(),
            IID_PPV_ARGS(root_signature.GetAddressOf())))) {
        return DAK_HW_DRIVER_ERROR;
    }

    D3D12_COMPUTE_PIPELINE_STATE_DESC pipeline_description{};
    pipeline_description.pRootSignature = root_signature.Get();
    pipeline_description.CS.pShaderBytecode = shader->GetBufferPointer();
    pipeline_description.CS.BytecodeLength = shader->GetBufferSize();
    pipeline_description.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;
    ComPtr<ID3D12PipelineState> pipeline;
    if (FAILED(device->CreateComputePipelineState(
            &pipeline_description, IID_PPV_ARGS(pipeline.GetAddressOf())))) {
        return DAK_HW_DRIVER_ERROR;
    }

    ComPtr<ID3D12CommandQueue> queue;
    D3D12_COMMAND_QUEUE_DESC queue_description{};
    queue_description.Type = D3D12_COMMAND_LIST_TYPE_COMPUTE;
    queue_description.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
    queue_description.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    queue_description.NodeMask = 0U;
    if (FAILED(device->CreateCommandQueue(
            &queue_description, IID_PPV_ARGS(queue.GetAddressOf())))) {
        return DAK_HW_DRIVER_ERROR;
    }

    ComPtr<ID3D12Resource> input_a;
    ComPtr<ID3D12Resource> input_b;
    ComPtr<ID3D12Resource> output_default;
    ComPtr<ID3D12Resource> output_readback;
    ComPtr<ID3D12Resource> query_readback;
    if (!create_buffer(device.Get(), left_bytes, D3D12_HEAP_TYPE_UPLOAD,
                       D3D12_RESOURCE_STATE_GENERIC_READ, D3D12_RESOURCE_FLAG_NONE, &input_a) ||
        !create_buffer(device.Get(), right_bytes, D3D12_HEAP_TYPE_UPLOAD,
                       D3D12_RESOURCE_STATE_GENERIC_READ, D3D12_RESOURCE_FLAG_NONE, &input_b) ||
        !create_buffer(device.Get(), output_bytes, D3D12_HEAP_TYPE_DEFAULT,
                       D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                       D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS, &output_default) ||
        !create_buffer(device.Get(), output_bytes, D3D12_HEAP_TYPE_READBACK,
                       D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_FLAG_NONE, &output_readback)) {
        return DAK_HW_DRIVER_ERROR;
    }

    void *mapped = nullptr;
    D3D12_RANGE no_read{ 0U, 0U };
    if (FAILED(input_a->Map(0U, &no_read, &mapped))) return DAK_HW_DRIVER_ERROR;
    std::memcpy(mapped, matrix_a, static_cast<size_t>(left_bytes));
    input_a->Unmap(0U, nullptr);
    if (FAILED(input_b->Map(0U, &no_read, &mapped))) return DAK_HW_DRIVER_ERROR;
    std::memcpy(mapped, matrix_b, static_cast<size_t>(right_bytes));
    input_b->Unmap(0U, nullptr);

    const UINT query_count = request->measured_iterations * 2U;
    D3D12_QUERY_HEAP_DESC query_description{};
    query_description.Count = query_count;
    query_description.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
    query_description.NodeMask = 0U;
    ComPtr<ID3D12QueryHeap> query_heap;
    if (FAILED(device->CreateQueryHeap(
            &query_description, IID_PPV_ARGS(query_heap.GetAddressOf()))) ||
        !create_buffer(device.Get(), static_cast<uint64_t>(query_count) * sizeof(uint64_t),
                       D3D12_HEAP_TYPE_READBACK, D3D12_RESOURCE_STATE_COPY_DEST,
                       D3D12_RESOURCE_FLAG_NONE, &query_readback)) {
        return DAK_HW_DRIVER_ERROR;
    }

    ComPtr<ID3D12CommandAllocator> allocator;
    if (FAILED(device->CreateCommandAllocator(
            D3D12_COMMAND_LIST_TYPE_COMPUTE, IID_PPV_ARGS(allocator.GetAddressOf())))) {
        return DAK_HW_DRIVER_ERROR;
    }
    ComPtr<ID3D12GraphicsCommandList> command_list;
    if (FAILED(device->CreateCommandList(
            0U, D3D12_COMMAND_LIST_TYPE_COMPUTE, allocator.Get(), pipeline.Get(),
            IID_PPV_ARGS(command_list.GetAddressOf())))) {
        return DAK_HW_DRIVER_ERROR;
    }

    command_list->SetComputeRootSignature(root_signature.Get());
    command_list->SetPipelineState(pipeline.Get());
    command_list->SetComputeRootShaderResourceView(0U, input_a->GetGPUVirtualAddress());
    command_list->SetComputeRootShaderResourceView(1U, input_b->GetGPUVirtualAddress());
    command_list->SetComputeRootUnorderedAccessView(2U, output_default->GetGPUVirtualAddress());
    const UINT constants[3] = { request->rows, request->inner, request->columns };
    command_list->SetComputeRoot32BitConstants(3U, 3U, constants, 0U);

    const UINT groups_x = (request->columns + 15U) / 16U;
    const UINT groups_y = (request->rows + 15U) / 16U;
    UINT measured_index = 0U;
    const UINT total_dispatches = request->warmup_iterations + request->measured_iterations;
    for (UINT iteration = 0U; iteration < total_dispatches; ++iteration) {
        const bool measured = iteration >= request->warmup_iterations;
        if (measured) {
            command_list->EndQuery(query_heap.Get(), D3D12_QUERY_TYPE_TIMESTAMP,
                                   measured_index * 2U);
        }
        command_list->Dispatch(groups_x, groups_y, 1U);
        if (measured) {
            command_list->EndQuery(query_heap.Get(), D3D12_QUERY_TYPE_TIMESTAMP,
                                   measured_index * 2U + 1U);
            ++measured_index;
        }
        if (iteration + 1U < total_dispatches) {
            D3D12_RESOURCE_BARRIER barrier{};
            barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
            barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
            barrier.UAV.pResource = output_default.Get();
            command_list->ResourceBarrier(1U, &barrier);
        }
    }

    D3D12_RESOURCE_BARRIER transition{};
    transition.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    transition.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    transition.Transition.pResource = output_default.Get();
    transition.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    transition.Transition.StateBefore = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    transition.Transition.StateAfter = D3D12_RESOURCE_STATE_COPY_SOURCE;
    command_list->ResourceBarrier(1U, &transition);
    command_list->CopyBufferRegion(output_readback.Get(), 0U, output_default.Get(), 0U, output_bytes);
    command_list->ResolveQueryData(query_heap.Get(), D3D12_QUERY_TYPE_TIMESTAMP,
                                   0U, query_count, query_readback.Get(), 0U);

    if (FAILED(command_list->Close())) return DAK_HW_DRIVER_ERROR;
    ComPtr<ID3D12Fence> fence;
    if (FAILED(device->CreateFence(0U, D3D12_FENCE_FLAG_NONE,
                                   IID_PPV_ARGS(fence.GetAddressOf())))) {
        return DAK_HW_DRIVER_ERROR;
    }

    const auto wall_start = std::chrono::steady_clock::now();
    ID3D12CommandList *lists[] = { command_list.Get() };
    queue->ExecuteCommandLists(1U, lists);
    constexpr UINT64 fence_value = 1U;
    if (FAILED(queue->Signal(fence.Get(), fence_value))) return DAK_HW_DEVICE_LOST;
    HANDLE event_handle = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (event_handle == nullptr) return DAK_HW_DRIVER_ERROR;
    HRESULT wait_status = S_OK;
    if (fence->GetCompletedValue() < fence_value) {
        if (FAILED(fence->SetEventOnCompletion(fence_value, event_handle)) ||
            WaitForSingleObject(event_handle, INFINITE) != WAIT_OBJECT_0) {
            wait_status = E_FAIL;
        }
    }
    CloseHandle(event_handle);
    const auto wall_end = std::chrono::steady_clock::now();
    result->host_submit_wait_time_ns = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(wall_end - wall_start).count());
    if (FAILED(wait_status)) return DAK_HW_DEVICE_LOST;

    D3D12_RANGE read_range{ 0U, static_cast<SIZE_T>(output_bytes) };
    if (FAILED(output_readback->Map(0U, &read_range, &mapped))) return DAK_HW_DRIVER_ERROR;
    std::memcpy(matrix_c, mapped, static_cast<size_t>(output_bytes));
    D3D12_RANGE no_write{ 0U, 0U };
    output_readback->Unmap(0U, &no_write);

    D3D12_RANGE query_range{ 0U, static_cast<SIZE_T>(query_count * sizeof(uint64_t)) };
    if (FAILED(query_readback->Map(0U, &query_range, &mapped))) return DAK_HW_DRIVER_ERROR;
    const uint64_t *timestamps = static_cast<const uint64_t *>(mapped);

    UINT64 timestamp_frequency = 0U;
    std::vector<uint64_t> times;
    if (SUCCEEDED(queue->GetTimestampFrequency(&timestamp_frequency)) && timestamp_frequency != 0U) {
        times.reserve(request->measured_iterations);
        for (UINT i = 0U; i < request->measured_iterations; ++i) {
            const uint64_t delta = timestamps[i * 2U + 1U] - timestamps[i * 2U];
            const long double ns = static_cast<long double>(delta) * 1000000000.0L /
                                   static_cast<long double>(timestamp_frequency);
            times.push_back(static_cast<uint64_t>(ns));
        }
    }
    query_readback->Unmap(0U, &no_write);
    store_statistics(times, result);
    result->gpu_timestamps_valid =
        times.size() == request->measured_iterations ? 1U : 0U;

    const size_t sample_count = std::min(static_cast<size_t>(output_elements), static_cast<size_t>(4096U));
    double maximum_error = 0.0;
    for (size_t sample = 0U; sample < sample_count; ++sample) {
        const size_t index = static_cast<size_t>(
            (static_cast<uint64_t>(sample) * static_cast<uint64_t>(output_elements)) /
            static_cast<uint64_t>(sample_count));
        const uint32_t row = static_cast<uint32_t>(index / request->columns);
        const uint32_t column = static_cast<uint32_t>(index % request->columns);
        double expected_value = 0.0;
        for (uint32_t k = 0U; k < request->inner; ++k) {
            expected_value += static_cast<double>(matrix_a[static_cast<size_t>(row) * request->inner + k]) *
                              static_cast<double>(matrix_b[static_cast<size_t>(k) * request->columns + column]);
        }
        maximum_error = std::max(maximum_error,
            std::fabs(static_cast<double>(matrix_c[index]) - expected_value));
    }

    double expected_checksum = 0.0;
    for (uint32_t k = 0U; k < request->inner; ++k) {
        double left_sum = 0.0;
        double right_sum = 0.0;
        for (uint32_t row = 0U; row < request->rows; ++row) {
            left_sum += static_cast<double>(matrix_a[static_cast<size_t>(row) * request->inner + k]);
        }
        for (uint32_t column = 0U; column < request->columns; ++column) {
            right_sum += static_cast<double>(matrix_b[static_cast<size_t>(k) * request->columns + column]);
        }
        expected_checksum += left_sum * right_sum;
    }

    double checksum = 0.0;
    for (size_t i = 0U; i < static_cast<size_t>(output_elements); ++i) {
        checksum += static_cast<double>(matrix_c[i]);
    }
    const double checksum_error = std::fabs(checksum - expected_checksum);
    const double checksum_mean_error =
        checksum_error / std::max(1.0, static_cast<double>(output_elements));
    result->operations = UINT64_C(2) * rows * inner * columns;
    result->input_bytes = left_bytes + right_bytes;
    result->output_bytes = output_bytes;
    result->maximum_absolute_error = maximum_error;
    result->checksum_error = checksum_error;
    result->checksum = checksum;
    result->validated = maximum_error <= 0.002 && checksum_mean_error <= 0.002;
    const auto call_end = std::chrono::steady_clock::now();
    result->host_wall_time_ns = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(call_end - call_start).count());
    return result->validated != 0U ? DAK_HW_OK : DAK_HW_VALIDATION_FAILED;
}

#endif
