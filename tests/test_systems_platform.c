#include "dak/executable_image.h"
#include "netstack.h"
#include "driver_registry.h"
#include "gpu_core.h"
#include "hypervisor.h"
#include "pci_config.h"
#include "udp_sockets.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <string.h>

static void put16(uint8_t *p, uint16_t value) {
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8u);
}
static void put32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8u);
    p[2] = (uint8_t)(value >> 16u);
    p[3] = (uint8_t)(value >> 24u);
}
static void put64(uint8_t *p, uint64_t value) {
    put32(p, (uint32_t)value);
    put32(p + 4u, (uint32_t)(value >> 32u));
}
static void putbe16(uint8_t *p, uint16_t value) {
    p[0] = (uint8_t)(value >> 8u);
    p[1] = (uint8_t)value;
}
static void putbe32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)(value >> 24u);
    p[1] = (uint8_t)(value >> 16u);
    p[2] = (uint8_t)(value >> 8u);
    p[3] = (uint8_t)value;
}

static void make_elf64(uint8_t image[120]) {
    uint8_t *ph;
    memset(image, 0, 120u);
    image[0] = 0x7fu; image[1] = 'E'; image[2] = 'L'; image[3] = 'F';
    image[4] = 2u; image[5] = 1u; image[6] = 1u;
    put16(image + 16u, 2u);
    put16(image + 18u, 62u);
    put32(image + 20u, 1u);
    put64(image + 24u, UINT64_C(0x400010));
    put64(image + 32u, 64u);
    put16(image + 52u, 64u);
    put16(image + 54u, 56u);
    put16(image + 56u, 1u);
    ph = image + 64u;
    put32(ph, 1u);
    put32(ph + 4u, 5u);
    put64(ph + 8u, 0u);
    put64(ph + 16u, UINT64_C(0x400000));
    put64(ph + 32u, 120u);
    put64(ph + 40u, 120u);
    put64(ph + 48u, 4096u);
}
static void make_pe64(uint8_t image[1024]) {
    const size_t nt = 0x80u;
    const size_t optional = nt + 24u;
    const size_t section = optional + 240u;
    memset(image, 0, 1024u);
    put16(image, 0x5a4du);
    put32(image + 0x3cu, (uint32_t)nt);
    put32(image + nt, 0x00004550u);
    put16(image + nt + 4u, 0x8664u);
    put16(image + nt + 6u, 1u);
    put16(image + nt + 20u, 240u);
    put16(image + optional, 0x20bu);
    put32(image + optional + 16u, 0x1000u);
    put64(image + optional + 24u, UINT64_C(0x140000000));
    put32(image + optional + 32u, 0x1000u);
    put32(image + optional + 36u, 0x200u);
    put32(image + optional + 56u, 0x2000u);
    put32(image + optional + 60u, 0x200u);
    memcpy(image + section, ".text", 5u);
    put32(image + section + 8u, 0x200u);
    put32(image + section + 12u, 0x1000u);
    put32(image + section + 16u, 0x200u);
    put32(image + section + 20u, 0x200u);
    put32(image + section + 36u, 0x60000020u);
}
static void make_macho64(uint8_t image[128]) {
    const size_t segment = 32u;
    const size_t main_command = segment + 72u;
    memset(image, 0, 128u);
    put32(image, 0xfeedfacfu);
    put32(image + 4u, 0x01000007u);
    put32(image + 12u, 2u);
    put32(image + 16u, 2u);
    put32(image + 20u, 96u);
    put32(image + segment, 0x19u);
    put32(image + segment + 4u, 72u);
    memcpy(image + segment + 8u, "__TEXT", 6u);
    put64(image + segment + 24u, UINT64_C(0x100000000));
    put64(image + segment + 32u, 0x1000u);
    put64(image + segment + 40u, 0u);
    put64(image + segment + 48u, 128u);
    put32(image + segment + 60u, 5u);
    put32(image + main_command, 0x80000028u);
    put32(image + main_command + 4u, 24u);
    put64(image + main_command + 8u, 112u);
}
static void test_executable_image_inspection(void) {
    uint8_t elf[120], pe[1024], macho[128], fat[156];
    dak_image_info info;
    dak_image_error error;
    make_elf64(elf);
    assert(dak_image_inspect(elf, sizeof elf, &info, &error) == DAK_IMAGE_OK);
    assert(info.format == DAK_IMAGE_FORMAT_ELF64);
    assert(info.architecture == DAK_IMAGE_ARCH_X86_64);
    assert(info.entry_point == UINT64_C(0x400010));
    assert(info.image_size == 120u);
    put32(elf + 64u + 4u, 7u);
    assert(dak_image_inspect(elf, sizeof elf, &info, &error) == DAK_IMAGE_WX_SEGMENT);

    make_pe64(pe);
    assert(dak_image_inspect(pe, sizeof pe, &info, &error) == DAK_IMAGE_OK);
    assert(info.format == DAK_IMAGE_FORMAT_PE32_PLUS);
    assert(info.entry_point == UINT64_C(0x140001000));
    put32(pe + 0x188u + 36u, 0xe0000020u);
    assert(dak_image_inspect(pe, sizeof pe, &info, &error) == DAK_IMAGE_WX_SEGMENT);

    make_macho64(macho);
    assert(dak_image_inspect(macho, sizeof macho, &info, &error) == DAK_IMAGE_OK);
    assert(info.format == DAK_IMAGE_FORMAT_MACHO64);
    assert(info.entry_point == UINT64_C(0x100000070));

    memset(fat, 0, sizeof fat);
    fat[0] = 0xcau; fat[1] = 0xfeu; fat[2] = 0xbau; fat[3] = 0xbeu;
    putbe32(fat + 4u, 1u);
    putbe32(fat + 8u, 0x01000007u);
    putbe32(fat + 12u, 3u);
    putbe32(fat + 16u, 28u);
    putbe32(fat + 20u, 128u);
    putbe32(fat + 24u, 2u);
    memcpy(fat + 28u, macho, sizeof macho);
    assert(dak_image_inspect(fat, sizeof fat, &info, &error) == DAK_IMAGE_OK);
    assert(info.format == DAK_IMAGE_FORMAT_FAT_MACHO && info.slice_count == 1u);
    assert(dak_image_inspect(pe, 8u, &info, &error) == DAK_IMAGE_TOO_SMALL);
}

static void make_ipv4_udp(uint8_t frame[46]) {
    uint8_t *ip = frame + 14u;
    uint8_t *udp = ip + 20u;
    memset(frame, 0, 46u);
    putbe16(frame + 12u, 0x0800u);
    ip[0] = 0x45u;
    putbe16(ip + 2u, 32u);
    ip[8u] = 64u;
    ip[9u] = 17u;
    putbe32(ip + 12u, 0x0a000001u);
    putbe32(ip + 16u, 0x0a000002u);
    putbe16(ip + 10u, dak_net_checksum(ip, 20u));
    putbe16(udp, 1234u);
    putbe16(udp + 2u, 53u);
    putbe16(udp + 4u, 12u);
    udp[8u] = 0x11u; udp[9u] = 0x22u; udp[10u] = 0x33u; udp[11u] = 0x44u;
}
static void test_network_protocol_and_routes(void) {
    uint8_t frame[46];
    dak_net_packet packet;
    dak_net_error error;
    dak_net_route routes[4];
    dak_net_route_table table;
    dak_net_route route;
    make_ipv4_udp(frame);
    assert(dak_net_parse_ethernet_ipv4(frame, sizeof frame, &packet, &error) == DAK_NET_OK);
    assert(packet.source_port == 1234u && packet.destination_port == 53u);
    assert(packet.payload_bytes == 4u && packet.payload[0] == 0x11u);
    assert(dak_net_checksum(frame + 14u, 20u) == 0u);

    frame[14u + 6u] = 0x20u;
    putbe16(frame + 14u + 10u, 0u);
    putbe16(frame + 14u + 10u, dak_net_checksum(frame + 14u, 20u));
    assert(dak_net_parse_ethernet_ipv4(frame, sizeof frame, &packet, &error) ==
           DAK_NET_FRAGMENTED);
    make_ipv4_udp(frame);
    frame[14u + 10u] ^= 0x01u;
    assert(dak_net_parse_ethernet_ipv4(frame, sizeof frame, &packet, &error) ==
           DAK_NET_BAD_CHECKSUM);

    assert(dak_net_route_table_init(&table, routes, 4u) == DAK_NET_OK);
    route = (dak_net_route){0u, 0u, 0x0a000001u, 100u, 1u, 0u, {0u}};
    assert(dak_net_route_add(&table, &route) == DAK_NET_OK);
    route = (dak_net_route){0x0a000000u, 0xffffff00u,
                            0u, 10u, 2u, 24u, {0u}};
    assert(dak_net_route_add(&table, &route) == DAK_NET_OK);
    assert(dak_net_route_add(&table, &route) == DAK_NET_ROUTE_DUPLICATE);
    assert(dak_net_route_lookup(&table, 0x0a00002au)->interface_id == 2u);
    assert(dak_net_route_lookup(&table, 0x08080808u)->interface_id == 1u);
}

typedef struct fake_driver_state {
    unsigned probes;
    unsigned starts;
    unsigned stops;
    int start_result;
} fake_driver_state;
static int fake_probe(void *context, const dak_device_descriptor *device) {
    fake_driver_state *state = (fake_driver_state *)context;
    ++state->probes;
    return device->vendor_id == 0x1234u ? 1 : 0;
}
static int fake_start(void *context, const dak_device_descriptor *device) {
    fake_driver_state *state = (fake_driver_state *)context;
    (void)device;
    ++state->starts;
    return state->start_result;
}
static int fake_stop(void *context, const dak_device_descriptor *device) {
    fake_driver_state *state = (fake_driver_state *)context;
    (void)device;
    ++state->stops;
    return 0;
}
static void test_driver_registry_lifecycle(void) {
    dak_device_record records[4];
    dak_driver_descriptor drivers[2];
    dak_driver_registry registry;
    fake_driver_state state = {0u, 0u, 0u, 0};
    dak_driver_descriptor driver;
    dak_device_descriptor device = {7u, 3u, DAK_DRIVER_BUS_PCI,
        0x1234u, 0x5678u, 0xffffu, 0u, 0u, 0u};
    assert(dak_driver_registry_init(&registry, records, 4u, drivers, 2u) == DAK_DRIVER_OK);
    memset(&driver, 0, sizeof driver);
    driver.id = 1u; driver.bus = DAK_DRIVER_BUS_PCI;
    driver.vendor_id = 0x1234u; driver.device_id = 0x5678u;
    driver.class_code = UINT16_MAX; driver.subclass = 0xffu;
    (void)strncpy(driver.name, "test-network-driver", sizeof driver.name - 1u);
    driver.ops.context = &state;
    driver.ops.probe = fake_probe; driver.ops.start = fake_start; driver.ops.stop = fake_stop;
    assert(dak_driver_register(&registry, &driver) == DAK_DRIVER_OK);
    assert(dak_driver_register(&registry, &driver) == DAK_DRIVER_DUPLICATE);
    assert(dak_driver_publish_device(&registry, &device) == DAK_DRIVER_OK);
    assert(dak_driver_bind(&registry, 7u) == DAK_DRIVER_OK);
    assert(dak_driver_find_device(&registry, 7u)->state == DAK_DEVICE_BOUND);
    assert(dak_driver_unbind(&registry, 7u, 2u) == DAK_DRIVER_STALE_GENERATION);
    assert(dak_driver_unbind(&registry, 7u, 3u) == DAK_DRIVER_OK);
    assert(state.probes == 1u && state.starts == 1u && state.stops == 1u);
}

typedef struct fake_gpu_state {
    uint64_t next_token;
    uint64_t next_sequence;
    uint64_t submitted;
    uint64_t completed;
    unsigned allocations;
    unsigned releases;
} fake_gpu_state;
static int fake_gpu_allocate(void *context, uint64_t bytes, uint32_t usage, uint64_t *token) {
    fake_gpu_state *state = (fake_gpu_state *)context;
    (void)bytes; (void)usage;
    *token = ++state->next_token;
    ++state->allocations;
    return 0;
}
static int fake_gpu_release(void *context, uint64_t token) {
    fake_gpu_state *state = (fake_gpu_state *)context;
    if (token == 0u) return -1;
    ++state->releases;
    return 0;
}
static int fake_gpu_submit(void *context, const dak_gpu_buffer *buffers,
                           size_t buffer_count, const dak_gpu_command *commands,
                           size_t count, uint64_t sequence) {
    fake_gpu_state *state = (fake_gpu_state *)context;
    if (buffers == NULL || buffer_count == 0u ||
        commands == NULL || count == 0u) return -1;
    state->next_sequence = sequence;
    state->submitted = sequence;
    return 0;
}
static int fake_gpu_completed(void *context, uint64_t sequence) {
    fake_gpu_state *state = (fake_gpu_state *)context;
    return sequence <= state->completed ? 1 : 0;
}
static void test_gpu_resource_and_submission_contract(void) {
    dak_gpu_device device;
    dak_gpu_buffer buffers[4];
    fake_gpu_state state = {0u, 0u, 0u, 0u, 0u, 0u};
    dak_gpu_backend backend = {&state, 1024u * 1024u,
        fake_gpu_allocate, fake_gpu_release, fake_gpu_submit, fake_gpu_completed};
    dak_gpu_buffer_handle source, destination;
    dak_gpu_command command;
    uint64_t sequence = 0u;
    int complete = 0;
    assert(dak_gpu_device_init(&device, buffers, 4u, &backend) == DAK_GPU_OK);
    assert(dak_gpu_buffer_create(&device, 1024u,
        DAK_GPU_BUFFER_READ | DAK_GPU_BUFFER_COPY_SOURCE,
        &source) == DAK_GPU_OK);
    assert(dak_gpu_buffer_create(&device, 1024u,
        DAK_GPU_BUFFER_WRITE | DAK_GPU_BUFFER_COPY_DESTINATION,
        &destination) == DAK_GPU_OK);
    memset(&command, 0, sizeof command);
    command.opcode = DAK_GPU_OP_COPY;
    command.destination_slot = destination.slot;
    command.destination_generation = destination.generation;
    command.source_slot = source.slot;
    command.source_generation = source.generation;
    command.length = 256u;
    assert(dak_gpu_submit(&device, &command, 1u, &sequence) == DAK_GPU_OK);
    assert(sequence == 1u && state.submitted == 1u);
    assert(dak_gpu_fence_complete(&device, sequence, &complete) == DAK_GPU_OK && complete == 0);
    assert(dak_gpu_buffer_destroy(&device, source) == DAK_GPU_BUSY);
    state.completed = sequence;
    assert(dak_gpu_fence_complete(&device, sequence, &complete) == DAK_GPU_OK && complete == 1);
    command.destination_offset = 900u;
    assert(dak_gpu_submit(&device, &command, 1u, &sequence) == DAK_GPU_OUT_OF_RANGE);
    assert(state.submitted == 1u);
    assert(dak_gpu_buffer_destroy(&device, source) == DAK_GPU_OK);
    assert(dak_gpu_buffer_destroy(&device, source) == DAK_GPU_STALE_HANDLE);
    assert(dak_gpu_buffer_destroy(&device, destination) == DAK_GPU_OK);
}

typedef struct fake_hv_state {
    uint64_t handle;
    unsigned creates, runs, stops, destroys;
} fake_hv_state;
static int fake_hv_create(void *context, const dak_hv_config *config, uint64_t *handle) {
    fake_hv_state *state = (fake_hv_state *)context;
    if (config->vcpu_count == 0u) return -1;
    ++state->creates; state->handle = 42u; *handle = state->handle; return 0;
}
static int fake_hv_run(void *context, uint64_t handle, uint32_t vcpu, uint64_t budget) {
    fake_hv_state *state = (fake_hv_state *)context;
    if (handle != state->handle || budget == 0u || vcpu >= 4u) return -1;
    ++state->runs; return 0;
}
static int fake_hv_stop(void *context, uint64_t handle) {
    fake_hv_state *state = (fake_hv_state *)context;
    if (handle != state->handle) return -1;
    ++state->stops; return 0;
}
static int fake_hv_destroy(void *context, uint64_t handle) {
    fake_hv_state *state = (fake_hv_state *)context;
    if (handle != state->handle) return -1;
    ++state->destroys; return 0;
}
static void test_hypervisor_policy_and_backend_lifecycle(void) {
    dak_hv_host host = {DAK_HV_FEATURE_VMX | DAK_HV_FEATURE_EPT |
        DAK_HV_FEATURE_IOMMU | DAK_HV_FEATURE_IRQ_REMAP,
        UINT64_C(512) * 1024u * 1024u, 4u, 0u};
    dak_hv_config config = {DAK_HV_MIN_MEMORY_BYTES, 2u, 0u, 1u, 1u, {0u}};
    fake_hv_state state = {0u, 0u, 0u, 0u, 0u};
    dak_hv_backend backend = {&state, fake_hv_create, fake_hv_run,
                              fake_hv_stop, fake_hv_destroy};
    dak_hv_vm vm;
    dak_hv_vm_init(&vm);
    assert(dak_hv_validate_config(&host, &config) == DAK_HV_OK);
    assert(dak_hv_vm_create(&vm, &host, &config, &backend, 1u) == DAK_HV_OK);
    assert(dak_hv_vm_run_vcpu(&vm, 2u, 100u) == DAK_HV_INVALID_VCPU);
    assert(dak_hv_vm_run_vcpu(&vm, 1u, 100u) == DAK_HV_OK);
    assert(dak_hv_vm_stop(&vm) == DAK_HV_OK);
    assert(dak_hv_vm_destroy(&vm) == DAK_HV_OK);
    assert(state.creates == 1u && state.runs == 1u &&
           state.stops == 1u && state.destroys == 1u);
    host.features = DAK_HV_FEATURE_VMX;
    assert(dak_hv_validate_config(&host, &config) == DAK_HV_UNSUPPORTED);
}

static void test_pci_configuration_snapshot(void) {
    uint8_t config[256] = {0u};
    dak_pci_device device;
    size_t error_offset = 0u;
    put16(config, 0x1234u);
    put16(config + 2u, 0x5678u);
    put16(config + 6u, (uint16_t)(1u << 4u));
    config[8u] = 1u; config[9u] = 0u;
    config[10u] = 6u; config[11u] = 1u;
    config[14u] = 0u;
    put32(config + 0x10u, 0x8000000cu);
    put32(config + 0x14u, 0x00000001u);
    put32(config + 0x18u, 0x0000c001u);
    put16(config + 0x2cu, 0x4321u);
    put16(config + 0x2eu, 0xabcd);
    config[0x34u] = 0x40u;
    config[0x40u] = 0x05u; config[0x41u] = 0x48u;
    config[0x48u] = 0x10u; config[0x49u] = 0u;
    assert(dak_pci_snapshot_parse(config, sizeof config, &device,
                                  &error_offset) == DAK_PCI_OK);
    assert(device.vendor_id == 0x1234u && device.device_id == 0x5678u);
    assert(device.subsystem_vendor_id == 0x4321u && device.subsystem_id == 0xabcdu);
    assert(device.bars[0].present != 0u && device.bars[0].is_64_bit != 0u);
    assert(device.bars[0].address == UINT64_C(0x180000000));
    assert(device.bars[2].is_io != 0u && device.bars[2].address == 0xc000u);
    assert(device.capability_count == 2u && device.capability_ids[1] == 0x10u);
    assert(dak_pci_snapshot_parse(config, 64u, &device, &error_offset) == DAK_PCI_TOO_SHORT);
    config[0x49u] = 0x40u;
    assert(dak_pci_snapshot_parse(config, sizeof config, &device,
                                  &error_offset) == DAK_PCI_CAPABILITY_CYCLE);
    config[0x49u] = 0u;
    put16(config, 0xffffu);
    assert(dak_pci_snapshot_parse(config, sizeof config, &device,
                                  &error_offset) == DAK_PCI_NO_DEVICE);
}
typedef struct fake_udp_state {
    unsigned transmissions;
    uint32_t last_destination;
    uint16_t last_destination_port;
    size_t last_length;
} fake_udp_state;
static int fake_udp_transmit(void *context, uint32_t source, uint32_t destination,
                             uint16_t source_port, uint16_t destination_port,
                             const void *payload, size_t payload_bytes) {
    fake_udp_state *state = (fake_udp_state *)context;
    if (source_port == 0u || destination_port == 0u ||
        source == UINT32_MAX || payload == NULL || payload_bytes == 0u) return -1;
    ++state->transmissions;
    state->last_destination = destination;
    state->last_destination_port = destination_port;
    state->last_length = payload_bytes;
    return 0;
}
static void test_udp_socket_table(void) {
    dak_udp_socket sockets[2];
    dak_udp_table table;
    dak_udp_handle handle, duplicate;
    dak_net_packet packet;
    dak_udp_received received;
    fake_udp_state tx = {0u, 0u, 0u, 0u};
    char output[8] = {0};
    const char payload[] = "test";
    assert(dak_udp_table_init(&table, sockets, 2u, &tx, fake_udp_transmit) == DAK_UDP_OK);
    assert(dak_udp_socket_open(&table, &handle) == DAK_UDP_OK);
    assert(dak_udp_socket_bind(&table, handle, 0x0a000002u, 53u) == DAK_UDP_OK);
    assert(dak_udp_socket_open(&table, &duplicate) == DAK_UDP_OK);
    assert(dak_udp_socket_bind(&table, duplicate, 0u, 53u) == DAK_UDP_PORT_IN_USE);
    assert(dak_udp_socket_send(&table, handle, 0x08080808u, 123u,
        payload, sizeof payload - 1u) == DAK_UDP_OK);
    assert(tx.transmissions == 1u && tx.last_destination == 0x08080808u &&
           tx.last_destination_port == 123u && tx.last_length == 4u);
    memset(&packet, 0, sizeof packet);
    packet.protocol = DAK_NET_TRANSPORT_UDP;
    packet.source_ipv4 = 0x0a000001u;
    packet.destination_ipv4 = 0x0a000002u;
    packet.source_port = 123u;
    packet.destination_port = 53u;
    packet.payload = (const uint8_t *)payload;
    packet.payload_bytes = 4u;
    assert(dak_udp_deliver(&table, &packet) == DAK_UDP_OK);
    assert(dak_udp_socket_receive(&table, handle, output, 2u,
        &received) == DAK_UDP_BUFFER_TOO_SMALL);
    assert(dak_udp_socket_receive(&table, handle, output, sizeof output,
        &received) == DAK_UDP_OK);
    assert(received.source_ipv4 == 0x0a000001u &&
           received.source_port == 123u && received.length == 4u);
    assert(memcmp(output, "test", 4u) == 0);
    assert(dak_udp_socket_close(&table, handle) == DAK_UDP_OK);
    assert(dak_udp_socket_send(&table, handle, 0x08080808u, 123u,
        payload, sizeof payload - 1u) == DAK_UDP_STALE_HANDLE);
}

int main(void) {
    test_executable_image_inspection();
    test_pci_configuration_snapshot();
    test_network_protocol_and_routes();
    test_udp_socket_table();
    test_driver_registry_lifecycle();
    test_gpu_resource_and_submission_contract();
    test_hypervisor_policy_and_backend_lifecycle();
    return 0;
}
