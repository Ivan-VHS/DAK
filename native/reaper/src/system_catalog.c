#include "dak/reaper/system.h"

#define OP(id, group, label, caps, effect_name) \
    { id, group, label, caps, effect_name }

static const DakSystemOperationInfo OPERATIONS[] = {
    OP(DAK_SYSTEM_PROCESS_SPAWN, DAK_SYSTEM_DOMAIN_PROCESS, "process.spawn", DAK_SYSTEM_CAP_PROCESS_CONTROL, "process.spawn"),
    OP(DAK_SYSTEM_PROCESS_WAIT, DAK_SYSTEM_DOMAIN_PROCESS, "process.wait", DAK_SYSTEM_CAP_PROCESS_INSPECT, "process.wait"),
    OP(DAK_SYSTEM_PROCESS_SIGNAL, DAK_SYSTEM_DOMAIN_PROCESS, "process.signal", DAK_SYSTEM_CAP_PROCESS_CONTROL, "process.signal"),
    OP(DAK_SYSTEM_PROCESS_EXIT, DAK_SYSTEM_DOMAIN_PROCESS, "process.exit", DAK_SYSTEM_CAP_PROCESS_CONTROL, "process.exit"),
    OP(DAK_SYSTEM_PROCESS_CURRENT_ID, DAK_SYSTEM_DOMAIN_PROCESS, "process.current_id", DAK_SYSTEM_CAP_PROCESS_INSPECT, "process.inspect"),
    OP(DAK_SYSTEM_PROCESS_PARENT_ID, DAK_SYSTEM_DOMAIN_PROCESS, "process.parent_id", DAK_SYSTEM_CAP_PROCESS_INSPECT, "process.inspect"),

    OP(DAK_SYSTEM_THREAD_SPAWN, DAK_SYSTEM_DOMAIN_THREAD, "thread.spawn", DAK_SYSTEM_CAP_THREAD_CONTROL, "thread.spawn"),
    OP(DAK_SYSTEM_THREAD_JOIN, DAK_SYSTEM_DOMAIN_THREAD, "thread.join", DAK_SYSTEM_CAP_THREAD_CONTROL, "thread.join"),
    OP(DAK_SYSTEM_THREAD_DETACH, DAK_SYSTEM_DOMAIN_THREAD, "thread.detach", DAK_SYSTEM_CAP_THREAD_CONTROL, "thread.detach"),
    OP(DAK_SYSTEM_THREAD_YIELD, DAK_SYSTEM_DOMAIN_THREAD, "thread.yield", DAK_SYSTEM_CAP_THREAD_CONTROL, "thread.schedule"),
    OP(DAK_SYSTEM_THREAD_SLEEP, DAK_SYSTEM_DOMAIN_THREAD, "thread.sleep", DAK_SYSTEM_CAP_THREAD_CONTROL, "thread.schedule"),
    OP(DAK_SYSTEM_THREAD_SET_PRIORITY, DAK_SYSTEM_DOMAIN_THREAD, "thread.set_priority", DAK_SYSTEM_CAP_THREAD_CONTROL, "thread.priority"),

    OP(DAK_SYSTEM_SYNC_MUTEX_CREATE, DAK_SYSTEM_DOMAIN_SYNC, "sync.mutex_create", DAK_SYSTEM_CAP_SYNC, "sync.create"),
    OP(DAK_SYSTEM_SYNC_MUTEX_LOCK, DAK_SYSTEM_DOMAIN_SYNC, "sync.mutex_lock", DAK_SYSTEM_CAP_SYNC, "sync.block"),
    OP(DAK_SYSTEM_SYNC_MUTEX_UNLOCK, DAK_SYSTEM_DOMAIN_SYNC, "sync.mutex_unlock", DAK_SYSTEM_CAP_SYNC, "sync.mutate"),
    OP(DAK_SYSTEM_SYNC_SEMAPHORE_POST, DAK_SYSTEM_DOMAIN_SYNC, "sync.semaphore_post", DAK_SYSTEM_CAP_SYNC, "sync.signal"),
    OP(DAK_SYSTEM_SYNC_SEMAPHORE_WAIT, DAK_SYSTEM_DOMAIN_SYNC, "sync.semaphore_wait", DAK_SYSTEM_CAP_SYNC, "sync.block"),
    OP(DAK_SYSTEM_SYNC_EVENT_SIGNAL, DAK_SYSTEM_DOMAIN_SYNC, "sync.event_signal", DAK_SYSTEM_CAP_SYNC, "sync.signal"),

    OP(DAK_SYSTEM_FS_OPEN, DAK_SYSTEM_DOMAIN_FILESYSTEM, "fs.open", DAK_SYSTEM_CAP_FS_HANDLE, "fs.open"),
    OP(DAK_SYSTEM_FS_READ, DAK_SYSTEM_DOMAIN_FILESYSTEM, "fs.read", DAK_SYSTEM_CAP_FS_READ, "fs.read"),
    OP(DAK_SYSTEM_FS_WRITE, DAK_SYSTEM_DOMAIN_FILESYSTEM, "fs.write", DAK_SYSTEM_CAP_FS_WRITE, "fs.write"),
    OP(DAK_SYSTEM_FS_SEEK, DAK_SYSTEM_DOMAIN_FILESYSTEM, "fs.seek", DAK_SYSTEM_CAP_FS_HANDLE, "fs.seek"),
    OP(DAK_SYSTEM_FS_STAT, DAK_SYSTEM_DOMAIN_FILESYSTEM, "fs.stat", DAK_SYSTEM_CAP_FS_HANDLE, "fs.metadata"),
    OP(DAK_SYSTEM_FS_CLOSE, DAK_SYSTEM_DOMAIN_FILESYSTEM, "fs.close", DAK_SYSTEM_CAP_FS_HANDLE, "fs.close"),
    OP(DAK_SYSTEM_FS_SYNC, DAK_SYSTEM_DOMAIN_FILESYSTEM, "fs.sync", DAK_SYSTEM_CAP_FS_WRITE, "fs.durable_sync"),
    OP(DAK_SYSTEM_FS_SYNC_DIRECTORY, DAK_SYSTEM_DOMAIN_FILESYSTEM, "fs.sync_directory", DAK_SYSTEM_CAP_FS_WRITE, "fs.directory_sync"),
    OP(DAK_SYSTEM_FS_ATOMIC_REPLACE, DAK_SYSTEM_DOMAIN_FILESYSTEM, "fs.atomic_replace", DAK_SYSTEM_CAP_FS_WRITE, "fs.atomic_replace"),

    OP(DAK_SYSTEM_CLOCK_MONOTONIC_NS, DAK_SYSTEM_DOMAIN_CLOCK, "clock.monotonic_ns", DAK_SYSTEM_CAP_CLOCK, "clock.read"),
    OP(DAK_SYSTEM_CLOCK_REALTIME_NS, DAK_SYSTEM_DOMAIN_CLOCK, "clock.realtime_ns", DAK_SYSTEM_CAP_CLOCK, "clock.read"),
    OP(DAK_SYSTEM_TIMER_CREATE, DAK_SYSTEM_DOMAIN_CLOCK, "timer.create", DAK_SYSTEM_CAP_CLOCK, "timer.create"),
    OP(DAK_SYSTEM_TIMER_WAIT, DAK_SYSTEM_DOMAIN_CLOCK, "timer.wait", DAK_SYSTEM_CAP_CLOCK, "timer.wait"),
    OP(DAK_SYSTEM_SLEEP_UNTIL, DAK_SYSTEM_DOMAIN_CLOCK, "clock.sleep_until", DAK_SYSTEM_CAP_CLOCK, "clock.block"),
    OP(DAK_SYSTEM_DEADLINE_AFTER, DAK_SYSTEM_DOMAIN_CLOCK, "clock.deadline_after", DAK_SYSTEM_CAP_CLOCK, "clock.calculate"),

    OP(DAK_SYSTEM_NET_SOCKET_OPEN, DAK_SYSTEM_DOMAIN_NETWORK, "net.socket_open", DAK_SYSTEM_CAP_NETWORK, "net.open"),
    OP(DAK_SYSTEM_NET_CONNECT, DAK_SYSTEM_DOMAIN_NETWORK, "net.connect", DAK_SYSTEM_CAP_NETWORK, "net.connect"),
    OP(DAK_SYSTEM_NET_SEND, DAK_SYSTEM_DOMAIN_NETWORK, "net.send", DAK_SYSTEM_CAP_NETWORK, "net.write"),
    OP(DAK_SYSTEM_NET_RECEIVE, DAK_SYSTEM_DOMAIN_NETWORK, "net.receive", DAK_SYSTEM_CAP_NETWORK, "net.read"),
    OP(DAK_SYSTEM_NET_SHUTDOWN, DAK_SYSTEM_DOMAIN_NETWORK, "net.shutdown", DAK_SYSTEM_CAP_NETWORK, "net.close"),
    OP(DAK_SYSTEM_NET_RESOLVE, DAK_SYSTEM_DOMAIN_NETWORK, "net.resolve", DAK_SYSTEM_CAP_NETWORK, "net.resolve"),

    OP(DAK_SYSTEM_CRYPTO_RANDOM_FILL, DAK_SYSTEM_DOMAIN_CRYPTO, "crypto.random_fill", DAK_SYSTEM_CAP_CRYPTO, "crypto.entropy"),
    OP(DAK_SYSTEM_CRYPTO_SHA256, DAK_SYSTEM_DOMAIN_CRYPTO, "crypto.sha256", DAK_SYSTEM_CAP_CRYPTO, "crypto.hash"),
    OP(DAK_SYSTEM_CRYPTO_HMAC_SHA256, DAK_SYSTEM_DOMAIN_CRYPTO, "crypto.hmac_sha256", DAK_SYSTEM_CAP_CRYPTO, "crypto.authenticate"),
    OP(DAK_SYSTEM_CRYPTO_CONSTANT_TIME_EQUAL, DAK_SYSTEM_DOMAIN_CRYPTO, "crypto.constant_time_equal", DAK_SYSTEM_CAP_CRYPTO, "crypto.compare"),
    OP(DAK_SYSTEM_CRYPTO_ZEROIZE, DAK_SYSTEM_DOMAIN_CRYPTO, "crypto.zeroize", DAK_SYSTEM_CAP_CRYPTO, "crypto.erase"),
    OP(DAK_SYSTEM_CRYPTO_KEY_IMPORT, DAK_SYSTEM_DOMAIN_CRYPTO, "crypto.key_import", DAK_SYSTEM_CAP_CRYPTO, "crypto.key_import"),

    OP(DAK_SYSTEM_DESKTOP_OUTPUT_ENUMERATE, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.output.enumerate", DAK_SYSTEM_CAP_DESKTOP_DISPLAY_READ, "desktop.display.read"),
    OP(DAK_SYSTEM_DESKTOP_SURFACE_CREATE, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.surface.create", DAK_SYSTEM_CAP_DESKTOP_SURFACE_PRESENT, "desktop.surface.create"),
    OP(DAK_SYSTEM_DESKTOP_SURFACE_COMMIT, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.surface.commit", DAK_SYSTEM_CAP_DESKTOP_SURFACE_PRESENT, "desktop.surface.present"),
    OP(DAK_SYSTEM_DESKTOP_WINDOW_CREATE, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.window.create", DAK_SYSTEM_CAP_DESKTOP_WINDOW_CREATE, "desktop.window.create"),
    OP(DAK_SYSTEM_DESKTOP_WINDOW_CONFIGURE, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.window.configure", DAK_SYSTEM_CAP_DESKTOP_WINDOW_CONTROL, "desktop.window.configure"),
    OP(DAK_SYSTEM_DESKTOP_WINDOW_DESTROY, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.window.destroy", DAK_SYSTEM_CAP_DESKTOP_WINDOW_CONTROL, "desktop.window.destroy"),
    OP(DAK_SYSTEM_DESKTOP_WINDOW_FOCUS, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.window.focus", DAK_SYSTEM_CAP_DESKTOP_WINDOW_CONTROL, "desktop.window.focus"),
    OP(DAK_SYSTEM_DESKTOP_INPUT_READ, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.input.read", DAK_SYSTEM_CAP_DESKTOP_INPUT_READ, "desktop.input.read"),
    OP(DAK_SYSTEM_DESKTOP_SESSION_SWITCH, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.session.switch", DAK_SYSTEM_CAP_DESKTOP_SESSION_CONTROL, "desktop.session.switch"),
    OP(DAK_SYSTEM_DESKTOP_NOTIFICATION_POST, DAK_SYSTEM_DOMAIN_DESKTOP, "desktop.notification.post", DAK_SYSTEM_CAP_DESKTOP_NOTIFICATION_POST, "desktop.notification.post"),

    OP(DAK_SYSTEM_GPU_DEVICE_ENUMERATE, DAK_SYSTEM_DOMAIN_GPU, "gpu.device.enumerate", DAK_SYSTEM_CAP_GPU_INFO, "gpu.enumerate"),
    OP(DAK_SYSTEM_GPU_RESOURCE_CREATE, DAK_SYSTEM_DOMAIN_GPU, "gpu.resource.create", DAK_SYSTEM_CAP_GPU_RESOURCE, "gpu.resource.create"),
    OP(DAK_SYSTEM_GPU_RESOURCE_DESTROY, DAK_SYSTEM_DOMAIN_GPU, "gpu.resource.destroy", DAK_SYSTEM_CAP_GPU_RESOURCE, "gpu.resource.destroy"),
    OP(DAK_SYSTEM_GPU_COMMAND_SUBMIT, DAK_SYSTEM_DOMAIN_GPU, "gpu.command.submit", DAK_SYSTEM_CAP_GPU_SUBMIT, "gpu.command.submit"),
    OP(DAK_SYSTEM_GPU_FENCE_WAIT, DAK_SYSTEM_DOMAIN_GPU, "gpu.fence.wait", DAK_SYSTEM_CAP_GPU_SUBMIT, "gpu.fence.wait"),

    OP(DAK_SYSTEM_AUDIO_DEVICE_ENUMERATE, DAK_SYSTEM_DOMAIN_AUDIO, "audio.device.enumerate", DAK_SYSTEM_CAP_AUDIO_DEVICE, "audio.device.enumerate"),
    OP(DAK_SYSTEM_AUDIO_STREAM_OPEN, DAK_SYSTEM_DOMAIN_AUDIO, "audio.stream.open", DAK_SYSTEM_CAP_AUDIO_DEVICE, "audio.stream.open"),
    OP(DAK_SYSTEM_AUDIO_STREAM_START, DAK_SYSTEM_DOMAIN_AUDIO, "audio.stream.start", DAK_SYSTEM_CAP_AUDIO_DEVICE, "audio.stream.start"),
    OP(DAK_SYSTEM_AUDIO_STREAM_PAUSE, DAK_SYSTEM_DOMAIN_AUDIO, "audio.stream.pause", DAK_SYSTEM_CAP_AUDIO_DEVICE, "audio.stream.pause"),
    OP(DAK_SYSTEM_AUDIO_STREAM_SUBMIT, DAK_SYSTEM_DOMAIN_AUDIO, "audio.stream.submit", DAK_SYSTEM_CAP_AUDIO_DEVICE, "audio.stream.submit"),
    OP(DAK_SYSTEM_AUDIO_STREAM_DRAIN, DAK_SYSTEM_DOMAIN_AUDIO, "audio.stream.drain", DAK_SYSTEM_CAP_AUDIO_DEVICE, "audio.stream.drain"),
    OP(DAK_SYSTEM_AUDIO_STREAM_CLOSE, DAK_SYSTEM_DOMAIN_AUDIO, "audio.stream.close", DAK_SYSTEM_CAP_AUDIO_DEVICE, "audio.stream.close"),

    OP(DAK_SYSTEM_CONSOLE_WRITE, DAK_SYSTEM_DOMAIN_CONSOLE, "console.write", DAK_SYSTEM_CAP_CONSOLE_WRITE, "console.write")
};

#undef OP

size_t dak_system_operation_count(void) {
    return sizeof(OPERATIONS) / sizeof(OPERATIONS[0]);
}

const DakSystemOperationInfo *dak_system_operation_at(size_t index) {
    return index < dak_system_operation_count() ? &OPERATIONS[index] : NULL;
}

const DakSystemOperationInfo *dak_system_operation_find(
    DakSystemOperation operation
) {
    size_t index;
    for (index = 0U; index < dak_system_operation_count(); ++index) {
        if (OPERATIONS[index].operation == operation) return &OPERATIONS[index];
    }
    return NULL;
}
