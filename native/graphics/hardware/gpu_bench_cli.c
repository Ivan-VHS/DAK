#include "dak/graphics/hardware_backend.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int parse_u32(const char *text, uint32_t *value)
{
    char *end = NULL;
    unsigned long parsed;
    if (text == NULL || value == NULL || text[0] == '\0') return 0;
    errno = 0;
    parsed = strtoul(text, &end, 10);
    if (errno != 0 || end == text || *end != '\0' || parsed > UINT32_MAX) return 0;
    *value = (uint32_t)parsed;
    return 1;
}

static DakHwBackend parse_backend(const char *text)
{
    if (text == NULL || strcmp(text, "all") == 0) return DAK_HW_BACKEND_ALL;
    if (strcmp(text, "vulkan") == 0) return DAK_HW_BACKEND_VULKAN;
    if (strcmp(text, "d3d12") == 0) return DAK_HW_BACKEND_D3D12;
    return (DakHwBackend)-1;
}

static void print_device(const DakHwDeviceInfo *device)
{
    printf("[%s:%u] %s  vendor=%04" PRIx32 " device=%04" PRIx32,
           dak_hw_backend_name(device->backend), device->device_index,
           device->name, device->vendor_id, device->device_id);
    if ((device->flags & DAK_HW_DEVICE_PCI_LOCATION_VALID) != 0U) {
        printf("  PCI=%04" PRIx32 ":%02" PRIx32 ":%02" PRIx32 ".%" PRIx32,
               device->pci_domain, device->pci_bus,
               device->pci_device, device->pci_function);
    } else if ((device->flags & DAK_HW_DEVICE_PCI_LOCATION_PARTIAL) != 0U) {
        printf("  PCI=domain-unknown:%02" PRIx32 ":%02" PRIx32 ".%" PRIx32,
               device->pci_bus, device->pci_device, device->pci_function);
    } else {
        printf("  PCI=not-reported");
    }
    printf("\n  local-memory=%" PRIu64 " bytes",
           device->device_local_memory_bytes);
    if ((device->flags & DAK_HW_DEVICE_MEMORY_BUDGET_VALID) != 0U) {
        printf(" budget=%" PRIu64 " usage=%" PRIu64,
               device->local_memory_budget_bytes,
               device->local_memory_usage_bytes);
    }
    printf("\n  queue-families=%" PRIu32 " compute-queues=%" PRIu32
           " queue-types=0x%02" PRIx32 "\n",
           device->queue_family_count, device->compute_queue_count,
           device->queue_capabilities);
    printf("  api-version=0x%08" PRIx32 " driver=%s flags=0x%02" PRIx32 "\n",
           device->api_version, device->driver, device->flags);
}

static int list_devices(DakHwBackend backend)
{
    DakHwDeviceInfo devices[DAK_HW_MAX_DEVICES * 2U];
    size_t count = 0U;
    DakHwStatus status = dak_hw_enumerate(
        backend, devices, sizeof(devices) / sizeof(devices[0]), &count);
    if (status != DAK_HW_OK) {
        fprintf(stderr, "device enumeration: %s\n", dak_hw_status_name(status));
        return status == DAK_HW_NO_DEVICE ? 2 : 1;
    }
    printf("found %zu adapter(s); compiled backends mask=0x%02" PRIx32 "\n",
           count, dak_hw_compiled_backends());
    for (size_t i = 0U; i < count; ++i) print_device(&devices[i]);
    return 0;
}

static int run_benchmark(
    DakHwBackend backend, uint32_t device_index, uint32_t size, int allow_software)
{
    DakHwDeviceInfo devices[DAK_HW_MAX_DEVICES];
    DakHwDeviceInfo *selected_device = NULL;
    size_t device_count = 0U;
    DakHwStatus inventory_status;
    DakHwMatmulRequest request;
    DakHwMatmulResult result;

    inventory_status = dak_hw_enumerate(
        backend, devices, sizeof(devices) / sizeof(devices[0]), &device_count);
    if (inventory_status != DAK_HW_OK) {
        fprintf(stderr, "device inventory: %s\\n", dak_hw_status_name(inventory_status));
        return inventory_status == DAK_HW_NO_DEVICE ? 2 : 1;
    }
    for (size_t i = 0U; i < device_count; ++i) {
        if (devices[i].device_index == device_index) {
            selected_device = &devices[i];
            break;
        }
    }
    if (selected_device == NULL) {
        fprintf(stderr, "device index %u was not found for %s\\n",
                device_index, dak_hw_backend_name(backend));
        return 2;
    }

    puts("selected hardware device:");
    print_device(selected_device);

    (void)memset(&request, 0, sizeof(request));
    request.abi_version = DAK_HW_ABI_VERSION;
    request.struct_size = (uint32_t)sizeof(request);
    request.rows = size;
    request.inner = size;
    request.columns = size;
    request.warmup_iterations = 2U;
    request.measured_iterations = 10U;
    request.allow_software_device = allow_software != 0 ? 1U : 0U;

    const DakHwStatus status = dak_hw_matmul_benchmark(
        backend, device_index, &request, &result);
    if (status != DAK_HW_OK) {
        fprintf(stderr, "hardware benchmark: %s\n", dak_hw_status_name(status));
        return 1;
    }

    printf("backend=%s device=%" PRIu32 " matrix=%" PRIu32 "x%" PRIu32 "x%" PRIu32 "\n",
           dak_hw_backend_name(backend), device_index,
           request.rows, request.inner, request.columns);
    printf("validated=%s max-sampled-error=%.9g checksum-error=%.9g checksum=%.12g\n",
           result.validated != 0U ? "yes" : "no",
           result.maximum_absolute_error, result.checksum_error, result.checksum);
    printf("host-call=%.3f ms queue-submit/fence=%.3f ms\n",
           (double)result.host_wall_time_ns / 1000000.0,
           (double)result.host_submit_wait_time_ns / 1000000.0);
    if (result.gpu_timestamps_valid != 0U) {
        printf("GPU kernel median=%.3f ms min=%.3f ms mean=%.3f ms\n",
               (double)result.median_kernel_time_ns / 1000000.0,
               (double)result.minimum_kernel_time_ns / 1000000.0,
               (double)result.mean_kernel_time_ns / 1000000.0);
        printf("median=%.3f GFLOP/s min=%.3f GFLOP/s mean=%.3f GFLOP/s\n",
               result.median_gflops, result.minimum_gflops, result.mean_gflops);
    } else {
        puts("GPU timestamps unavailable; kernel throughput not reported.");
    }
    printf("input=%" PRIu64 " bytes output=%" PRIu64 " bytes\n",
           result.input_bytes, result.output_bytes);
    return result.validated != 0U ? 0 : 1;
}

static void print_usage(const char *program)
{
    printf("Usage:\n");
    printf("  %s list [all|vulkan|d3d12]\n", program);
    printf("  %s bench <vulkan|d3d12> <device-index> <matrix-size> [--allow-software]\n", program);
    printf("\nBench executes FP32 matrix multiplication on the selected adapter.\n");
    printf("Software devices are excluded unless --allow-software is explicitly supplied.\n");
}

int main(int argc, char **argv)
{
    if (argc == 1 || strcmp(argv[1], "list") == 0) {
        DakHwBackend backend = DAK_HW_BACKEND_ALL;
        if (argc > 3) {
            print_usage(argv[0]);
            return 2;
        }
        if (argc > 2) backend = parse_backend(argv[2]);
        if (backend < DAK_HW_BACKEND_ALL || backend > DAK_HW_BACKEND_D3D12) {
            print_usage(argv[0]);
            return 2;
        }
        return list_devices(backend);
    }

    if (strcmp(argv[1], "bench") == 0) {
        DakHwBackend backend;
        uint32_t device_index = 0U;
        uint32_t matrix_size = 0U;
        int allow_software = 0;
        if (argc < 5 || argc > 6) {
            print_usage(argv[0]);
            return 2;
        }
        backend = parse_backend(argv[2]);
        if ((backend != DAK_HW_BACKEND_VULKAN && backend != DAK_HW_BACKEND_D3D12) ||
            !parse_u32(argv[3], &device_index) ||
            !parse_u32(argv[4], &matrix_size) ||
            matrix_size == 0U || matrix_size > 4096U) {
            print_usage(argv[0]);
            return 2;
        }
        if (argc == 6) {
            if (strcmp(argv[5], "--allow-software") != 0) {
                print_usage(argv[0]);
                return 2;
            }
            allow_software = 1;
        }
        return run_benchmark(backend, device_index, matrix_size, allow_software);
    }

    print_usage(argv[0]);
    return 2;
}
