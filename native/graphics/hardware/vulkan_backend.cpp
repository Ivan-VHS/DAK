#include "dak/graphics/hardware_backend.h"

#if defined(DAK_HAVE_VULKAN)

#include <vulkan/vulkan.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

#ifndef DAK_VULKAN_MATMUL_SHADER_PATH
#error "DAK_VULKAN_MATMUL_SHADER_PATH must point to the compiled SPIR-V shader"
#endif

namespace {

struct Buffer {
    VkBuffer handle = VK_NULL_HANDLE;
    VkDeviceMemory memory = VK_NULL_HANDLE;
    VkDeviceSize size = 0;
    bool coherent = false;
};

struct VulkanContext {
    VkInstance instance = VK_NULL_HANDLE;
    VkPhysicalDevice physical = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue queue = VK_NULL_HANDLE;
    uint32_t queue_family = 0;
    uint32_t timestamp_valid_bits = 0;
    float timestamp_period = 0.0F;
    VkDescriptorSetLayout descriptor_layout = VK_NULL_HANDLE;
    VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;
    VkDescriptorPool descriptor_pool = VK_NULL_HANDLE;
    VkDescriptorSet descriptor_set = VK_NULL_HANDLE;
    VkCommandPool command_pool = VK_NULL_HANDLE;
    VkCommandBuffer command_buffer = VK_NULL_HANDLE;
    VkFence fence = VK_NULL_HANDLE;
    VkQueryPool query_pool = VK_NULL_HANDLE;

    ~VulkanContext()
    {
        if (device != VK_NULL_HANDLE) {
            (void)vkDeviceWaitIdle(device);
            if (query_pool != VK_NULL_HANDLE) vkDestroyQueryPool(device, query_pool, nullptr);
            if (fence != VK_NULL_HANDLE) vkDestroyFence(device, fence, nullptr);
            if (command_pool != VK_NULL_HANDLE) vkDestroyCommandPool(device, command_pool, nullptr);
            if (descriptor_pool != VK_NULL_HANDLE) vkDestroyDescriptorPool(device, descriptor_pool, nullptr);
            if (pipeline != VK_NULL_HANDLE) vkDestroyPipeline(device, pipeline, nullptr);
            if (pipeline_layout != VK_NULL_HANDLE) vkDestroyPipelineLayout(device, pipeline_layout, nullptr);
            if (descriptor_layout != VK_NULL_HANDLE) vkDestroyDescriptorSetLayout(device, descriptor_layout, nullptr);
            vkDestroyDevice(device, nullptr);
        }
        if (instance != VK_NULL_HANDLE) vkDestroyInstance(instance, nullptr);
    }
};

bool has_device_extension(VkPhysicalDevice physical, const char *name)
{
    uint32_t count = 0U;
    if (vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr) != VK_SUCCESS) {
        return false;
    }
    std::vector<VkExtensionProperties> extensions(count);
    if (vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data()) != VK_SUCCESS) {
        return false;
    }
    return std::any_of(extensions.begin(), extensions.end(), [name](const VkExtensionProperties &item) {
        return std::strcmp(item.extensionName, name) == 0;
    });
}

VkResult create_instance(VkInstance *instance)
{
    VkApplicationInfo application{};
    application.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    application.pApplicationName = "Duck Hardware Compute";
    application.applicationVersion = 1U;
    application.pEngineName = "DAK Compute Fabric";
    application.engineVersion = 1U;
    application.apiVersion = VK_API_VERSION_1_1;

    VkInstanceCreateInfo create_info{};
    create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    create_info.pApplicationInfo = &application;
    return vkCreateInstance(&create_info, nullptr, instance);
}

bool enumerate_physical_devices(VkInstance instance, std::vector<VkPhysicalDevice> *physical_devices)
{
    uint32_t count = 0U;
    if (physical_devices == nullptr ||
        vkEnumeratePhysicalDevices(instance, &count, nullptr) != VK_SUCCESS ||
        count == 0U) {
        return false;
    }
    physical_devices->resize(count);
    return vkEnumeratePhysicalDevices(instance, &count, physical_devices->data()) == VK_SUCCESS;
}

void fill_device_info(
    VkPhysicalDevice physical, uint32_t index, DakHwDeviceInfo *output)
{
    VkPhysicalDeviceProperties properties{};
    VkPhysicalDeviceMemoryProperties memory{};
    uint32_t queue_count = 0U;
    std::vector<VkQueueFamilyProperties> queues;

    std::memset(output, 0, sizeof(*output));
    output->abi_version = DAK_HW_ABI_VERSION;
    output->struct_size = static_cast<uint32_t>(sizeof(*output));
    output->backend = DAK_HW_BACKEND_VULKAN;
    output->device_index = index;

    const bool pci_extension = has_device_extension(physical, VK_EXT_PCI_BUS_INFO_EXTENSION_NAME);
    VkPhysicalDevicePCIBusInfoPropertiesEXT pci{};
    VkPhysicalDeviceProperties2 properties2{};
    properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    if (pci_extension) {
        pci.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PCI_BUS_INFO_PROPERTIES_EXT;
        properties2.pNext = &pci;
        vkGetPhysicalDeviceProperties2(physical, &properties2);
        properties = properties2.properties;
        output->pci_domain = pci.pciDomain;
        output->pci_bus = pci.pciBus;
        output->pci_device = pci.pciDevice;
        output->pci_function = pci.pciFunction;
        output->flags |= DAK_HW_DEVICE_PCI_LOCATION_VALID;
    } else {
        vkGetPhysicalDeviceProperties(physical, &properties);
    }

    output->vendor_id = properties.vendorID;
    output->device_id = properties.deviceID;
    output->api_version = properties.apiVersion;
    output->driver_version = properties.driverVersion;
    (void)std::strncpy(output->name, properties.deviceName, sizeof(output->name) - 1U);
    (void)std::snprintf(output->driver, sizeof(output->driver), "Vulkan driver 0x%08x",
                        properties.driverVersion);

    switch (properties.deviceType) {
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
        output->flags |= DAK_HW_DEVICE_DISCRETE;
        break;
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
        output->flags |= DAK_HW_DEVICE_INTEGRATED;
        break;
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
        output->flags |= DAK_HW_DEVICE_VIRTUAL;
        break;
    case VK_PHYSICAL_DEVICE_TYPE_CPU:
        output->flags |= DAK_HW_DEVICE_SOFTWARE;
        break;
    default:
        break;
    }

    vkGetPhysicalDeviceMemoryProperties(physical, &memory);
    for (uint32_t heap = 0U; heap < memory.memoryHeapCount; ++heap) {
        if ((memory.memoryHeaps[heap].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0U) {
            output->device_local_memory_bytes += memory.memoryHeaps[heap].size;
        }
    }

    vkGetPhysicalDeviceQueueFamilyProperties(physical, &queue_count, nullptr);
    queues.resize(queue_count);
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &queue_count, queues.data());
    output->queue_family_count = queue_count;
    for (const VkQueueFamilyProperties &queue : queues) {
        if (queue.queueCount == 0U) continue;
        if ((queue.queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0U) {
            output->queue_capabilities |= DAK_HW_QUEUE_GRAPHICS;
        }
        if ((queue.queueFlags & VK_QUEUE_COMPUTE_BIT) != 0U) {
            output->queue_capabilities |= DAK_HW_QUEUE_COMPUTE;
            output->compute_queue_count += queue.queueCount;
        }
        if ((queue.queueFlags & VK_QUEUE_TRANSFER_BIT) != 0U) {
            output->queue_capabilities |= DAK_HW_QUEUE_TRANSFER;
        }
    }

    if (has_device_extension(physical, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME)) {
        VkPhysicalDeviceMemoryBudgetPropertiesEXT budget{};
        budget.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT;
        VkPhysicalDeviceMemoryProperties2 memory2{};
        memory2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2;
        memory2.pNext = &budget;
        vkGetPhysicalDeviceMemoryProperties2(physical, &memory2);
        for (uint32_t heap = 0U; heap < memory2.memoryProperties.memoryHeapCount; ++heap) {
            if ((memory2.memoryProperties.memoryHeaps[heap].flags &
                 VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) != 0U) {
                output->local_memory_budget_bytes += budget.heapBudget[heap];
                output->local_memory_usage_bytes += budget.heapUsage[heap];
            }
        }
        output->flags |= DAK_HW_DEVICE_MEMORY_BUDGET_VALID;
    }
}

bool choose_compute_family(
    VkPhysicalDevice physical, uint32_t *family_index, uint32_t *timestamp_bits)
{
    uint32_t count = 0U;
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, families.data());

    int best_score = -1;
    for (uint32_t i = 0U; i < count; ++i) {
        const VkQueueFamilyProperties &family = families[i];
        if (family.queueCount == 0U ||
            (family.queueFlags & VK_QUEUE_COMPUTE_BIT) == 0U) {
            continue;
        }
        int score = 1;
        if ((family.queueFlags & VK_QUEUE_GRAPHICS_BIT) == 0U) score += 2;
        if ((family.queueFlags & VK_QUEUE_TRANSFER_BIT) != 0U) score += 1;
        if (score > best_score) {
            best_score = score;
            *family_index = i;
            *timestamp_bits = family.timestampValidBits;
        }
    }
    return best_score >= 0;
}

uint32_t find_memory_type(
    VkPhysicalDevice physical, uint32_t type_bits,
    VkMemoryPropertyFlags required, VkMemoryPropertyFlags preferred,
    bool *coherent)
{
    VkPhysicalDeviceMemoryProperties memory{};
    vkGetPhysicalDeviceMemoryProperties(physical, &memory);
    uint32_t best = UINT32_MAX;
    uint32_t best_score = 0U;
    for (uint32_t i = 0U; i < memory.memoryTypeCount; ++i) {
        if ((type_bits & (1U << i)) == 0U) continue;
        const VkMemoryPropertyFlags flags = memory.memoryTypes[i].propertyFlags;
        if ((flags & required) != required) continue;
        uint32_t score = 0U;
        VkMemoryPropertyFlags preferred_bits = flags & preferred;
        while (preferred_bits != 0U) {
            preferred_bits &= preferred_bits - 1U;
            ++score;
        }
        if (best == UINT32_MAX || score > best_score) {
            best = i;
            best_score = score;
        }
    }
    if (best != UINT32_MAX && coherent != nullptr) {
        *coherent = (memory.memoryTypes[best].propertyFlags &
                     VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0U;
    }
    return best;
}

bool create_buffer(
    VulkanContext *context, VkDeviceSize size, VkBufferUsageFlags usage,
    VkMemoryPropertyFlags required, VkMemoryPropertyFlags preferred,
    Buffer *buffer)
{
    VkBufferCreateInfo buffer_info{};
    buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    buffer_info.size = size;
    buffer_info.usage = usage;
    buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    if (vkCreateBuffer(context->device, &buffer_info, nullptr, &buffer->handle) != VK_SUCCESS) {
        return false;
    }

    VkMemoryRequirements requirements{};
    vkGetBufferMemoryRequirements(context->device, buffer->handle, &requirements);
    const uint32_t memory_type = find_memory_type(
        context->physical, requirements.memoryTypeBits, required, preferred, &buffer->coherent);
    if (memory_type == UINT32_MAX) return false;

    VkMemoryAllocateInfo allocation{};
    allocation.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocation.allocationSize = requirements.size;
    allocation.memoryTypeIndex = memory_type;
    if (vkAllocateMemory(context->device, &allocation, nullptr, &buffer->memory) != VK_SUCCESS) {
        return false;
    }
    if (vkBindBufferMemory(context->device, buffer->handle, buffer->memory, 0U) != VK_SUCCESS) {
        return false;
    }
    buffer->size = size;
    return true;
}

void destroy_buffer(VulkanContext *context, Buffer *buffer)
{
    if (buffer->handle != VK_NULL_HANDLE) vkDestroyBuffer(context->device, buffer->handle, nullptr);
    if (buffer->memory != VK_NULL_HANDLE) vkFreeMemory(context->device, buffer->memory, nullptr);
    *buffer = Buffer{};
}

bool upload_buffer(VulkanContext *context, Buffer *buffer, const void *data, size_t bytes)
{
    void *mapped = nullptr;
    if (vkMapMemory(context->device, buffer->memory, 0U, VK_WHOLE_SIZE,
                    0U, &mapped) != VK_SUCCESS) {
        return false;
    }
    std::memcpy(mapped, data, bytes);
    if (!buffer->coherent) {
        VkMappedMemoryRange range{};
        range.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
        range.memory = buffer->memory;
        range.offset = 0U;
        range.size = VK_WHOLE_SIZE;
        const VkResult flush_result = vkFlushMappedMemoryRanges(context->device, 1U, &range);
        vkUnmapMemory(context->device, buffer->memory);
        return flush_result == VK_SUCCESS;
    }
    vkUnmapMemory(context->device, buffer->memory);
    return true;
}

bool download_buffer(VulkanContext *context, Buffer *buffer, void *data, size_t bytes)
{
    void *mapped = nullptr;
    if (vkMapMemory(context->device, buffer->memory, 0U, VK_WHOLE_SIZE,
                    0U, &mapped) != VK_SUCCESS) {
        return false;
    }
    if (!buffer->coherent) {
        VkMappedMemoryRange range{};
        range.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
        range.memory = buffer->memory;
        range.offset = 0U;
        range.size = VK_WHOLE_SIZE;
        if (vkInvalidateMappedMemoryRanges(context->device, 1U, &range) != VK_SUCCESS) {
            vkUnmapMemory(context->device, buffer->memory);
            return false;
        }
    }
    std::memcpy(data, mapped, bytes);
    vkUnmapMemory(context->device, buffer->memory);
    return true;
}

bool load_spirv(std::vector<uint32_t> *words)
{
    if (words == nullptr) return false;
    std::ifstream file(DAK_VULKAN_MATMUL_SHADER_PATH, std::ios::binary | std::ios::ate);
    if (!file) {
        file.clear();
#ifdef DAK_VULKAN_INSTALL_SHADER_PATH
        file.open(DAK_VULKAN_INSTALL_SHADER_PATH, std::ios::binary | std::ios::ate);
#endif
    }
    if (!file) return false;
    const std::streamsize bytes = file.tellg();
    if (bytes <= 0 || (bytes % 4) != 0) return false;
    words->resize(static_cast<size_t>(bytes / 4));
    file.seekg(0, std::ios::beg);
    return static_cast<bool>(file.read(
        reinterpret_cast<char *>(words->data()), bytes));
}

bool initialize_device(VulkanContext *context, uint32_t index)
{
    std::vector<VkPhysicalDevice> physical_devices;
    if (create_instance(&context->instance) != VK_SUCCESS ||
        !enumerate_physical_devices(context->instance, &physical_devices) ||
        index >= physical_devices.size()) {
        return false;
    }

    context->physical = physical_devices[index];
    if (!choose_compute_family(context->physical, &context->queue_family,
                               &context->timestamp_valid_bits)) {
        return false;
    }

    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(context->physical, &properties);
    context->timestamp_period = properties.limits.timestampPeriod;

    const float priority = 1.0F;
    VkDeviceQueueCreateInfo queue_info{};
    queue_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue_info.queueFamilyIndex = context->queue_family;
    queue_info.queueCount = 1U;
    queue_info.pQueuePriorities = &priority;

    std::vector<const char *> extensions;
    if (has_device_extension(context->physical, VK_EXT_PCI_BUS_INFO_EXTENSION_NAME)) {
        extensions.push_back(VK_EXT_PCI_BUS_INFO_EXTENSION_NAME);
    }
    if (has_device_extension(context->physical, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME)) {
        extensions.push_back(VK_EXT_MEMORY_BUDGET_EXTENSION_NAME);
    }
    VkDeviceCreateInfo device_info{};
    device_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    device_info.queueCreateInfoCount = 1U;
    device_info.pQueueCreateInfos = &queue_info;
    device_info.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    device_info.ppEnabledExtensionNames = extensions.data();
    if (vkCreateDevice(context->physical, &device_info, nullptr, &context->device) != VK_SUCCESS) {
        return false;
    }
    vkGetDeviceQueue(context->device, context->queue_family, 0U, &context->queue);
    return context->queue != VK_NULL_HANDLE;
}

DakHwStatus prepare_pipeline(VulkanContext *context)
{
    std::vector<uint32_t> shader_words;
    if (!load_spirv(&shader_words)) return DAK_HW_DRIVER_ERROR;

    VkDescriptorSetLayoutBinding bindings[3]{};
    for (uint32_t i = 0U; i < 3U; ++i) {
        bindings[i].binding = i;
        bindings[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        bindings[i].descriptorCount = 1U;
        bindings[i].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    }
    VkDescriptorSetLayoutCreateInfo descriptor_info{};
    descriptor_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    descriptor_info.bindingCount = 3U;
    descriptor_info.pBindings = bindings;
    if (vkCreateDescriptorSetLayout(context->device, &descriptor_info, nullptr,
                                    &context->descriptor_layout) != VK_SUCCESS) {
        return DAK_HW_DRIVER_ERROR;
    }

    VkPushConstantRange push_constants{};
    push_constants.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    push_constants.offset = 0U;
    push_constants.size = 3U * sizeof(uint32_t);
    VkPipelineLayoutCreateInfo layout_info{};
    layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    layout_info.setLayoutCount = 1U;
    layout_info.pSetLayouts = &context->descriptor_layout;
    layout_info.pushConstantRangeCount = 1U;
    layout_info.pPushConstantRanges = &push_constants;
    if (vkCreatePipelineLayout(context->device, &layout_info, nullptr,
                               &context->pipeline_layout) != VK_SUCCESS) {
        return DAK_HW_DRIVER_ERROR;
    }

    VkShaderModuleCreateInfo shader_info{};
    shader_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    shader_info.codeSize = shader_words.size() * sizeof(uint32_t);
    shader_info.pCode = shader_words.data();
    VkShaderModule shader = VK_NULL_HANDLE;
    if (vkCreateShaderModule(context->device, &shader_info, nullptr, &shader) != VK_SUCCESS) {
        return DAK_HW_DRIVER_ERROR;
    }

    VkPipelineShaderStageCreateInfo stage{};
    stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    stage.module = shader;
    stage.pName = "main";
    VkComputePipelineCreateInfo pipeline_info{};
    pipeline_info.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    pipeline_info.stage = stage;
    pipeline_info.layout = context->pipeline_layout;
    const VkResult pipeline_result = vkCreateComputePipelines(
        context->device, VK_NULL_HANDLE, 1U, &pipeline_info, nullptr, &context->pipeline);
    vkDestroyShaderModule(context->device, shader, nullptr);
    if (pipeline_result != VK_SUCCESS) return DAK_HW_DRIVER_ERROR;

    VkDescriptorPoolSize pool_size{};
    pool_size.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    pool_size.descriptorCount = 3U;
    VkDescriptorPoolCreateInfo pool_info{};
    pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pool_info.maxSets = 1U;
    pool_info.poolSizeCount = 1U;
    pool_info.pPoolSizes = &pool_size;
    if (vkCreateDescriptorPool(context->device, &pool_info, nullptr,
                               &context->descriptor_pool) != VK_SUCCESS) {
        return DAK_HW_DRIVER_ERROR;
    }

    VkDescriptorSetAllocateInfo set_info{};
    set_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    set_info.descriptorPool = context->descriptor_pool;
    set_info.descriptorSetCount = 1U;
    set_info.pSetLayouts = &context->descriptor_layout;
    if (vkAllocateDescriptorSets(context->device, &set_info,
                                 &context->descriptor_set) != VK_SUCCESS) {
        return DAK_HW_DRIVER_ERROR;
    }

    VkCommandPoolCreateInfo command_pool_info{};
    command_pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    command_pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    command_pool_info.queueFamilyIndex = context->queue_family;
    if (vkCreateCommandPool(context->device, &command_pool_info, nullptr,
                            &context->command_pool) != VK_SUCCESS) {
        return DAK_HW_DRIVER_ERROR;
    }

    VkCommandBufferAllocateInfo command_info{};
    command_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    command_info.commandPool = context->command_pool;
    command_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    command_info.commandBufferCount = 1U;
    if (vkAllocateCommandBuffers(context->device, &command_info,
                                 &context->command_buffer) != VK_SUCCESS) {
        return DAK_HW_DRIVER_ERROR;
    }

    VkFenceCreateInfo fence_info{};
    fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    if (vkCreateFence(context->device, &fence_info, nullptr, &context->fence) != VK_SUCCESS) {
        return DAK_HW_DRIVER_ERROR;
    }
    return DAK_HW_OK;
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

extern "C" DakHwStatus dak_hw_vulkan_enumerate(
    DakHwDeviceInfo *devices, size_t capacity, size_t *count)
{
    if (count == nullptr || (devices == nullptr && capacity != 0U)) {
        return DAK_HW_INVALID_ARGUMENT;
    }
    *count = 0U;

    VkInstance instance = VK_NULL_HANDLE;
    if (create_instance(&instance) != VK_SUCCESS) return DAK_HW_DRIVER_ERROR;
    std::vector<VkPhysicalDevice> physical_devices;
    if (!enumerate_physical_devices(instance, &physical_devices)) {
        vkDestroyInstance(instance, nullptr);
        return DAK_HW_NO_DEVICE;
    }

    const size_t total = std::min(physical_devices.size(), static_cast<size_t>(DAK_HW_MAX_DEVICES));
    *count = total;
    if (devices != nullptr && capacity < total) {
        vkDestroyInstance(instance, nullptr);
        return DAK_HW_CAPACITY;
    }
    if (devices != nullptr) {
        for (size_t i = 0U; i < total; ++i) {
            fill_device_info(physical_devices[i], static_cast<uint32_t>(i), &devices[i]);
        }
    }
    vkDestroyInstance(instance, nullptr);
    return total == 0U ? DAK_HW_NO_DEVICE : DAK_HW_OK;
}

extern "C" extern "C" DakHwStatus dak_hw_vulkan_matmul(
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
    VulkanContext context;
    if (!initialize_device(&context, device_index)) return DAK_HW_NO_DEVICE;

    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(context.physical, &properties);
    if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU &&
        request->allow_software_device == 0U) {
        return DAK_HW_UNSUPPORTED;
    }

    const uint64_t rows = request->rows;
    const uint64_t inner = request->inner;
    const uint64_t columns = request->columns;
    const uint64_t left_elements = rows * inner;
    const uint64_t right_elements = inner * columns;
    const uint64_t output_elements = rows * columns;
    const VkDeviceSize left_bytes = static_cast<VkDeviceSize>(left_elements * sizeof(float));
    const VkDeviceSize right_bytes = static_cast<VkDeviceSize>(right_elements * sizeof(float));
    const VkDeviceSize output_bytes = static_cast<VkDeviceSize>(output_elements * sizeof(float));

    const uint32_t groups_x = (request->columns + 15U) / 16U;
    const uint32_t groups_y = (request->rows + 15U) / 16U;
    if (groups_x > properties.limits.maxComputeWorkGroupCount[0] ||
        groups_y > properties.limits.maxComputeWorkGroupCount[1]) {
        return DAK_HW_CAPACITY;
    }

    const float *matrix_a = input_left;
    const float *matrix_b = input_right;
    float *matrix_c = output_data;

    Buffer device_left;
    Buffer device_right;
    Buffer device_output;
    Buffer upload_left;
    Buffer upload_right;
    Buffer readback_output;
    const VkBufferUsageFlags storage_usage =
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    const VkMemoryPropertyFlags host_required = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;
    const VkMemoryPropertyFlags host_preferred =
        VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT;

    const bool buffers_ready =
        create_buffer(&context, left_bytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                      VK_BUFFER_USAGE_TRANSFER_DST_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &device_left) &&
        create_buffer(&context, right_bytes, storage_usage,
                      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                      &device_right) &&
        create_buffer(&context, output_bytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                      VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                      VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &device_output) &&
        create_buffer(&context, left_bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                      host_required, host_preferred, &upload_left) &&
        create_buffer(&context, right_bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                      host_required, host_preferred, &upload_right) &&
        create_buffer(&context, output_bytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                      host_required, host_preferred, &readback_output);
    if (!buffers_ready ||
        !upload_buffer(&context, &upload_left, matrix_a, static_cast<size_t>(left_bytes)) ||
        !upload_buffer(&context, &upload_right, matrix_b, static_cast<size_t>(right_bytes))) {
        destroy_buffer(&context, &device_left);
        destroy_buffer(&context, &device_right);
        destroy_buffer(&context, &device_output);
        destroy_buffer(&context, &upload_left);
        destroy_buffer(&context, &upload_right);
        destroy_buffer(&context, &readback_output);
        return DAK_HW_DRIVER_ERROR;
    }

    DakHwStatus pipeline_status = prepare_pipeline(&context);
    if (pipeline_status != DAK_HW_OK) {
        destroy_buffer(&context, &device_left);
        destroy_buffer(&context, &device_right);
        destroy_buffer(&context, &device_output);
        destroy_buffer(&context, &upload_left);
        destroy_buffer(&context, &upload_right);
        destroy_buffer(&context, &readback_output);
        return pipeline_status;
    }

    VkDescriptorBufferInfo buffer_infos[3]{};
    buffer_infos[0] = { device_left.handle, 0U, left_bytes };
    buffer_infos[1] = { device_right.handle, 0U, right_bytes };
    buffer_infos[2] = { device_output.handle, 0U, output_bytes };
    VkWriteDescriptorSet writes[3]{};
    for (uint32_t i = 0U; i < 3U; ++i) {
        writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[i].dstSet = context.descriptor_set;
        writes[i].dstBinding = i;
        writes[i].descriptorCount = 1U;
        writes[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        writes[i].pBufferInfo = &buffer_infos[i];
    }
    vkUpdateDescriptorSets(context.device, 3U, writes, 0U, nullptr);

    const uint32_t total_dispatches =
        request->warmup_iterations + request->measured_iterations;
    const bool timestamps_available = context.timestamp_valid_bits != 0U &&
                                      context.timestamp_period > 0.0F;
    if (timestamps_available) {
        VkQueryPoolCreateInfo query_info{};
        query_info.sType = VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO;
        query_info.queryType = VK_QUERY_TYPE_TIMESTAMP;
        query_info.queryCount = request->measured_iterations * 2U;
        if (vkCreateQueryPool(context.device, &query_info, nullptr,
                              &context.query_pool) != VK_SUCCESS) {
            destroy_buffer(&context, &device_left);
            destroy_buffer(&context, &device_right);
            destroy_buffer(&context, &device_output);
            destroy_buffer(&context, &upload_left);
            destroy_buffer(&context, &upload_right);
            destroy_buffer(&context, &readback_output);
            return DAK_HW_DRIVER_ERROR;
        }
    }

    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (vkBeginCommandBuffer(context.command_buffer, &begin) != VK_SUCCESS) {
        destroy_buffer(&context, &device_left);
        destroy_buffer(&context, &device_right);
        destroy_buffer(&context, &device_output);
        destroy_buffer(&context, &upload_left);
        destroy_buffer(&context, &upload_right);
        destroy_buffer(&context, &readback_output);
        return DAK_HW_DRIVER_ERROR;
    }
    if (timestamps_available) {
        vkCmdResetQueryPool(context.command_buffer, context.query_pool,
                            0U, request->measured_iterations * 2U);
    }

    VkBufferCopy left_copy{ 0U, 0U, left_bytes };
    VkBufferCopy right_copy{ 0U, 0U, right_bytes };
    vkCmdCopyBuffer(context.command_buffer, upload_left.handle, device_left.handle, 1U, &left_copy);
    vkCmdCopyBuffer(context.command_buffer, upload_right.handle, device_right.handle, 1U, &right_copy);

    VkBufferMemoryBarrier upload_barriers[2]{};
    const VkBuffer upload_handles[2] = { device_left.handle, device_right.handle };
    const VkDeviceSize upload_sizes[2] = { left_bytes, right_bytes };
    for (uint32_t i = 0U; i < 2U; ++i) {
        upload_barriers[i].sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
        upload_barriers[i].srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        upload_barriers[i].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        upload_barriers[i].srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        upload_barriers[i].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        upload_barriers[i].buffer = upload_handles[i];
        upload_barriers[i].offset = 0U;
        upload_barriers[i].size = upload_sizes[i];
    }
    vkCmdPipelineBarrier(context.command_buffer, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0U,
                         0U, nullptr, 2U, upload_barriers, 0U, nullptr);

    vkCmdBindPipeline(context.command_buffer, VK_PIPELINE_BIND_POINT_COMPUTE, context.pipeline);
    vkCmdBindDescriptorSets(context.command_buffer, VK_PIPELINE_BIND_POINT_COMPUTE,
                            context.pipeline_layout, 0U, 1U, &context.descriptor_set, 0U, nullptr);
    const uint32_t push_constants[3] = { request->rows, request->inner, request->columns };
    vkCmdPushConstants(context.command_buffer, context.pipeline_layout,
                       VK_SHADER_STAGE_COMPUTE_BIT, 0U, sizeof(push_constants), push_constants);

    uint32_t measured_index = 0U;
    for (uint32_t iteration = 0U; iteration < total_dispatches; ++iteration) {
        const bool measured = iteration >= request->warmup_iterations;
        if (measured && timestamps_available) {
            vkCmdWriteTimestamp(context.command_buffer, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                                context.query_pool, measured_index * 2U);
        }
        vkCmdDispatch(context.command_buffer, groups_x, groups_y, 1U);
        if (measured && timestamps_available) {
            vkCmdWriteTimestamp(context.command_buffer, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                                context.query_pool, measured_index * 2U + 1U);
            ++measured_index;
        }
        if (iteration + 1U < total_dispatches) {
            VkBufferMemoryBarrier output_barrier{};
            output_barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
            output_barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
            output_barrier.dstAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
            output_barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            output_barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            output_barrier.buffer = device_output.handle;
            output_barrier.offset = 0U;
            output_barrier.size = output_bytes;
            vkCmdPipelineBarrier(context.command_buffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                                 VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0U,
                                 0U, nullptr, 1U, &output_barrier, 0U, nullptr);
        }
    }

    VkBufferMemoryBarrier result_barrier{};
    result_barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    result_barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
    result_barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
    result_barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    result_barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    result_barrier.buffer = device_output.handle;
    result_barrier.offset = 0U;
    result_barrier.size = output_bytes;
    vkCmdPipelineBarrier(context.command_buffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                         VK_PIPELINE_STAGE_TRANSFER_BIT, 0U,
                         0U, nullptr, 1U, &result_barrier, 0U, nullptr);

    VkBufferCopy output_copy{ 0U, 0U, output_bytes };
    vkCmdCopyBuffer(context.command_buffer, device_output.handle,
                    readback_output.handle, 1U, &output_copy);
    VkBufferMemoryBarrier host_barrier{};
    host_barrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
    host_barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    host_barrier.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
    host_barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    host_barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    host_barrier.buffer = readback_output.handle;
    host_barrier.offset = 0U;
    host_barrier.size = output_bytes;
    vkCmdPipelineBarrier(context.command_buffer, VK_PIPELINE_STAGE_TRANSFER_BIT,
                         VK_PIPELINE_STAGE_HOST_BIT, 0U,
                         0U, nullptr, 1U, &host_barrier, 0U, nullptr);

    if (vkEndCommandBuffer(context.command_buffer) != VK_SUCCESS) {
        destroy_buffer(&context, &device_left);
        destroy_buffer(&context, &device_right);
        destroy_buffer(&context, &device_output);
        destroy_buffer(&context, &upload_left);
        destroy_buffer(&context, &upload_right);
        destroy_buffer(&context, &readback_output);
        return DAK_HW_DRIVER_ERROR;
    }

    const auto wall_start = std::chrono::steady_clock::now();
    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.commandBufferCount = 1U;
    submit.pCommandBuffers = &context.command_buffer;
    if (vkQueueSubmit(context.queue, 1U, &submit, context.fence) != VK_SUCCESS ||
        vkWaitForFences(context.device, 1U, &context.fence, VK_TRUE, UINT64_MAX) != VK_SUCCESS) {
        destroy_buffer(&context, &device_left);
        destroy_buffer(&context, &device_right);
        destroy_buffer(&context, &device_output);
        destroy_buffer(&context, &upload_left);
        destroy_buffer(&context, &upload_right);
        destroy_buffer(&context, &readback_output);
        return DAK_HW_DEVICE_LOST;
    }
    const auto wall_end = std::chrono::steady_clock::now();
    result->host_submit_wait_time_ns = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(wall_end - wall_start).count());

    if (!download_buffer(&context, &readback_output, matrix_c,
                         static_cast<size_t>(output_bytes))) {
        destroy_buffer(&context, &device_left);
        destroy_buffer(&context, &device_right);
        destroy_buffer(&context, &device_output);
        destroy_buffer(&context, &upload_left);
        destroy_buffer(&context, &upload_right);
        destroy_buffer(&context, &readback_output);
        return DAK_HW_DRIVER_ERROR;
    }

    result->host_wall_time_ns = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(wall_end - wall_start).count());
    result->operations = UINT64_C(2) * rows * inner * columns;
    result->input_bytes = static_cast<uint64_t>(left_bytes + right_bytes);
    result->output_bytes = static_cast<uint64_t>(output_bytes);
    if (timestamps_available) {
        std::vector<uint64_t> query_values(request->measured_iterations * 2U);
        if (vkGetQueryPoolResults(context.device, context.query_pool, 0U,
                request->measured_iterations * 2U,
                query_values.size() * sizeof(uint64_t), query_values.data(),
                sizeof(uint64_t), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT) != VK_SUCCESS) {
            destroy_buffer(&context, &device_left);
            destroy_buffer(&context, &device_right);
            destroy_buffer(&context, &device_output);
            destroy_buffer(&context, &upload_left);
            destroy_buffer(&context, &upload_right);
            destroy_buffer(&context, &readback_output);
            return DAK_HW_DRIVER_ERROR;
        }
        std::vector<uint64_t> times;
        times.reserve(request->measured_iterations);
        const uint64_t mask = context.timestamp_valid_bits >= 64U
            ? std::numeric_limits<uint64_t>::max()
            : ((UINT64_C(1) << context.timestamp_valid_bits) - 1U);
        for (uint32_t i = 0U; i < request->measured_iterations; ++i) {
            const uint64_t start = query_values[i * 2U] & mask;
            const uint64_t end = query_values[i * 2U + 1U] & mask;
            const uint64_t ticks = (end - start) & mask;
            const long double ns = static_cast<long double>(ticks) *
                                   static_cast<long double>(context.timestamp_period);
            times.push_back(static_cast<uint64_t>(ns));
        }
        store_statistics(times, result);
        result->gpu_timestamps_valid = times.size() == request->measured_iterations ? 1U : 0U;
    }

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
    result->maximum_absolute_error = maximum_error;
    result->checksum_error = checksum_error;
    result->checksum = checksum;
    result->validated = maximum_error <= 0.002 && checksum_mean_error <= 0.002;

    destroy_buffer(&context, &device_left);
    destroy_buffer(&context, &device_right);
    destroy_buffer(&context, &device_output);
    destroy_buffer(&context, &upload_left);
    destroy_buffer(&context, &upload_right);
    destroy_buffer(&context, &readback_output);
    const auto call_end = std::chrono::steady_clock::now();
    result->host_wall_time_ns = static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(call_end - call_start).count());
    return result->validated != 0U ? DAK_HW_OK : DAK_HW_VALIDATION_FAILED;
}

#endif
