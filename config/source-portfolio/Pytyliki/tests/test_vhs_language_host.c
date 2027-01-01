#define _POSIX_C_SOURCE 200809L
#include "vhs_language_host.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int test_copy_text(char *destination, size_t capacity, const char *source) {
    size_t length;
    if (destination == NULL || source == NULL || capacity == 0u) return 0;
    length = strlen(source);
    if (length >= capacity) return 0;
    memcpy(destination, source, length + 1u);
    return 1;
}

static int verify_signature(const unsigned char *manifest, size_t manifest_size,
                            const unsigned char *signature, size_t signature_size,
                            const char *expected_digest, void *context) {
    (void)context;
    return manifest != NULL && manifest_size == 8u &&
           memcmp(manifest, "VLF-MAN1", 8u) == 0 &&
           signature != NULL && signature_size == 2u &&
           memcmp(signature, "ok", 2u) == 0 &&
           expected_digest != NULL &&
           strcmp(expected_digest, "d8b92a12595e6175addc7ab7c904c22b75a2f5bc56c9a1022e787c18da394468") == 0;
}

static void set_language(pl_vlf_language_v1 *language) {
    memset(language, 0, sizeof(*language));
    language->struct_size = (uint32_t)sizeof(*language);
    language->abi_version = PL_VLF_ABI_VERSION;
    assert(test_copy_text(language->id, sizeof(language->id), "python"));
    assert(test_copy_text(language->display_name, sizeof(language->display_name), "Python"));
    language->extension_count = 1u;
    assert(test_copy_text(language->extensions[0], sizeof(language->extensions[0]), ".py"));
    language->max_source_bytes = UINT64_C(1048576);
}

static void set_toolchain(pl_vlf_toolchain_v1 *toolchain) {
#if defined(_WIN32)
    static const char *candidates[] = { "cmd.exe" };
#else
    static const char *candidates[] = { "sh" };
#endif
    memset(toolchain, 0, sizeof(*toolchain));
    toolchain->struct_size = (uint32_t)sizeof(*toolchain);
    toolchain->abi_version = PL_VLF_ABI_VERSION;
    assert(test_copy_text(toolchain->id, sizeof(toolchain->id), "python.default"));
    assert(pl_vlf_toolchain_discover(candidates, 1u,
                                     toolchain->absolute_path,
                                     sizeof(toolchain->absolute_path)) == PL_VLF_OK);
    assert(test_copy_text(toolchain->version, sizeof(toolchain->version), "host-discovered-unprobed"));
    assert(pl_vlf_toolchain_digest(toolchain->absolute_path,
                                   toolchain->executable_digest) == PL_VLF_OK);
    toolchain->available = 1u;
}

static void set_adapter(pl_vlf_adapter_v1 *adapter) {
    memset(adapter, 0, sizeof(*adapter));
    adapter->struct_size = (uint32_t)sizeof(*adapter);
    adapter->abi_version = PL_VLF_ABI_VERSION;
    assert(test_copy_text(adapter->id, sizeof(adapter->id), "python.interpreter.v1"));
    assert(test_copy_text(adapter->language_id, sizeof(adapter->language_id), "python"));
    assert(test_copy_text(adapter->version, sizeof(adapter->version), "1.0.0"));
    assert(test_copy_text(adapter->toolchain_id, sizeof(adapter->toolchain_id), "python.default"));
    assert(test_copy_text(adapter->manifest_digest, sizeof(adapter->manifest_digest),
        "d8b92a12595e6175addc7ab7c904c22b75a2f5bc56c9a1022e787c18da394468"));
    adapter->frontend_kind = PL_VLF_FRONTEND_INTERPRETER;
    adapter->state = PL_VLF_ADAPTER_PROFILED;
    adapter->declared_effects = PL_VLF_EFFECT_FILE_READ;
    adapter->required_capabilities = PL_VLF_CAP_PROCESS_SPAWN | PL_VLF_CAP_WORKSPACE_READ;
    adapter->max_source_bytes = UINT64_C(1048576);
    adapter->max_memory_bytes = UINT64_C(268435456);
    adapter->max_steps = UINT64_C(10000000);
    adapter->max_wall_time_ms = UINT64_C(30000);
    adapter->positive_cases = 1u;
    adapter->negative_cases = 1u;
    adapter->boundary_cases = 1u;
    adapter->conformance_passed = 1u;
    adapter->network_denied = 1u;
}

static void test_registry_rejects_invalid_and_duplicate_entries(void) {
    pl_vlf_registry_v1 registry;
    pl_vlf_language_v1 language;
    pl_vlf_toolchain_v1 toolchain;

    pl_vlf_registry_init(&registry);
    set_language(&language);
    assert(pl_vlf_language_register(&registry, &language) == PL_VLF_OK);
    assert(pl_vlf_language_register(&registry, &language) == PL_VLF_DUPLICATE);

    set_toolchain(&toolchain);
    assert(pl_vlf_toolchain_register(&registry, &toolchain) == PL_VLF_OK);
    assert(pl_vlf_toolchain_register(&registry, &toolchain) == PL_VLF_DUPLICATE);

    language.extension_count = PL_VLF_MAX_EXTENSIONS + 1u;
    assert(pl_vlf_language_register(&registry, &language) == PL_VLF_INVALID_ARGUMENT);
}

static void test_adapter_install_requires_conformance_and_trust(void) {
    pl_vlf_registry_v1 registry;
    pl_vlf_language_v1 language;
    pl_vlf_toolchain_v1 toolchain;
    pl_vlf_adapter_v1 adapter;

    static const unsigned char manifest[] = "VLF-MAN1";
    static const unsigned char signature[] = "ok";

    pl_vlf_registry_init(&registry);
    set_language(&language);
    set_toolchain(&toolchain);
    set_adapter(&adapter);

    assert(pl_vlf_language_register(&registry, &language) == PL_VLF_OK);
    {
        pl_vlf_toolchain_v1 tampered = toolchain;
        tampered.executable_digest[0] = tampered.executable_digest[0] == '0' ? '1' : '0';
        assert(pl_vlf_toolchain_register(&registry, &tampered) == PL_VLF_UNTRUSTED);
    }
    assert(pl_vlf_toolchain_register(&registry, &toolchain) == PL_VLF_OK);

    adapter.conformance_passed = 0u;
    assert(pl_vlf_adapter_install(&registry, &adapter, manifest, 8u, signature, 2u,
                                  verify_signature, NULL) == PL_VLF_CONFORMANCE_REQUIRED);

    adapter.conformance_passed = 1u;
    {
        static const unsigned char altered_manifest[] = "VLF-MAN2";
        assert(pl_vlf_adapter_install(&registry, &adapter, altered_manifest, 8u,
                                      signature, 2u, verify_signature, NULL) == PL_VLF_UNTRUSTED);
    }
    assert(pl_vlf_adapter_install(&registry, &adapter, manifest, 8u, signature, 2u,
                                  NULL, NULL) == PL_VLF_INVALID_ARGUMENT);

    assert(pl_vlf_adapter_install(&registry, &adapter, manifest, 8u, signature, 2u,
                                  verify_signature, NULL) == PL_VLF_OK);
    assert(registry.adapter_count == 1u);
    assert(registry.adapters[0].state == PL_VLF_ADAPTER_VERIFIED);
    assert(registry.adapters[0].signature_verified == 1u);

    assert(pl_vlf_adapter_install(&registry, &adapter, manifest, 8u, signature, 2u,
                                  verify_signature, NULL) == PL_VLF_DUPLICATE);
}

static void test_execution_admission_is_fail_closed(void) {
    pl_vlf_registry_v1 registry;
    pl_vlf_language_v1 language;
    pl_vlf_toolchain_v1 toolchain, resolved_toolchain;
    pl_vlf_adapter_v1 adapter, resolved_adapter;
    pl_vlf_execution_request_v1 request;
    static const unsigned char manifest[] = "VLF-MAN1";
    static const unsigned char signature[] = "ok";
    static const char *arguments[] = { "script.py" };

    pl_vlf_registry_init(&registry);
    set_language(&language);
    set_toolchain(&toolchain);
    set_adapter(&adapter);
    assert(pl_vlf_language_register(&registry, &language) == PL_VLF_OK);
    assert(pl_vlf_toolchain_register(&registry, &toolchain) == PL_VLF_OK);
    assert(pl_vlf_adapter_install(&registry, &adapter, manifest, 8u, signature, 2u,
                                  verify_signature, NULL) == PL_VLF_OK);
    assert(pl_vlf_adapter_resolve(&registry, adapter.id, &resolved_adapter,
                                  &resolved_toolchain) == PL_VLF_OK);

    memset(&request, 0, sizeof(request));
    request.struct_size = (uint32_t)sizeof(request);
    request.abi_version = PL_VLF_ABI_VERSION;
    assert(test_copy_text(request.adapter_id, sizeof(request.adapter_id), adapter.id));
#if defined(_WIN32)
    request.sandbox_directory = "C:\\VLF\\session";
#else
    request.sandbox_directory = "/tmp/vlf-session";
#endif
    request.arguments = arguments;
    request.argument_count = 1u;
    request.requested_effects = PL_VLF_EFFECT_FILE_READ;
    request.granted_capabilities = PL_VLF_CAP_PROCESS_SPAWN | PL_VLF_CAP_WORKSPACE_READ;
    request.memory_limit_bytes = UINT64_C(134217728);
    request.step_budget = UINT64_C(1000000);
    request.wall_time_limit_ms = UINT64_C(10000);
    request.explicit_user_consent = 1u;
    request.require_network_denied = 1u;

    assert(pl_vlf_execution_admit(&registry, &request, &resolved_adapter,
                                  &resolved_toolchain) == PL_VLF_OK);

    request.explicit_user_consent = 0u;
    assert(pl_vlf_execution_admit(&registry, &request, &resolved_adapter,
                                  &resolved_toolchain) == PL_VLF_INVALID_ARGUMENT);

    request.explicit_user_consent = 1u;
    request.requested_effects |= PL_VLF_EFFECT_NETWORK;
    assert(pl_vlf_execution_admit(&registry, &request, &resolved_adapter,
                                  &resolved_toolchain) == PL_VLF_CAPABILITY_DENIED);

    request.requested_effects = PL_VLF_EFFECT_FILE_READ;
    request.granted_capabilities = PL_VLF_CAP_WORKSPACE_READ;
    assert(pl_vlf_execution_admit(&registry, &request, &resolved_adapter,
                                  &resolved_toolchain) == PL_VLF_CAPABILITY_DENIED);

    request.granted_capabilities = PL_VLF_CAP_PROCESS_SPAWN | PL_VLF_CAP_WORKSPACE_READ;
    request.requested_effects = PL_VLF_EFFECT_FILE_WRITE;
    assert(pl_vlf_execution_admit(&registry, &request, &resolved_adapter,
                                  &resolved_toolchain) == PL_VLF_CAPABILITY_DENIED);

    request.requested_effects = PL_VLF_EFFECT_FILE_READ;
    request.granted_capabilities = PL_VLF_CAP_PROCESS_SPAWN;
    assert(pl_vlf_execution_admit(&registry, &request, &resolved_adapter,
                                  &resolved_toolchain) == PL_VLF_CAPABILITY_DENIED);

    request.granted_capabilities = PL_VLF_CAP_PROCESS_SPAWN | PL_VLF_CAP_WORKSPACE_READ;
    request.requested_effects = PL_VLF_EFFECT_DEVICE;
    assert(pl_vlf_execution_admit(&registry, &request, &resolved_adapter,
                                  &resolved_toolchain) == PL_VLF_CAPABILITY_DENIED);

    request.requested_effects = PL_VLF_EFFECT_UNSAFE;
    assert(pl_vlf_execution_admit(&registry, &request, &resolved_adapter,
                                  &resolved_toolchain) == PL_VLF_CAPABILITY_DENIED);

    request.requested_effects = PL_VLF_EFFECT_FILE_READ;
    request.runtime_path_count = 1u;
    {
        static const char *extra_path[] = { "/etc" };
        request.runtime_readonly_paths = extra_path;
        assert(pl_vlf_execution_admit(&registry, &request, &resolved_adapter,
                                      &resolved_toolchain) == PL_VLF_CAPABILITY_DENIED);
        request.runtime_path_count = 0u;
        request.runtime_readonly_paths = NULL;
    }

    request.memory_limit_bytes = adapter.max_memory_bytes + 1u;
    assert(pl_vlf_execution_admit(&registry, &request, &resolved_adapter,
                                  &resolved_toolchain) == PL_VLF_BUDGET_DENIED);
}

static void test_persistent_adapter_install_is_atomic_and_versioned(void) {
    pl_vlf_registry_v1 registry;
    pl_vlf_language_v1 language;
    pl_vlf_toolchain_v1 toolchain;
    pl_vlf_adapter_v1 adapter;
    static const unsigned char manifest[] = "VLF-MAN1";
    static const unsigned char signature[] = "ok";
    char installed_path[PL_VLF_PATH_CAP];
    char first_installed_path[PL_VLF_PATH_CAP];
    char root[PL_VLF_PATH_CAP];
#if defined(_WIN32)
    char temporary_root[MAX_PATH];
    DWORD root_length = GetTempPathA(MAX_PATH, temporary_root);
    assert(root_length > 0u && root_length < MAX_PATH);
    (void)snprintf(root, sizeof(root), "%sVLF-Adapter-Store-%lu",
                   temporary_root, (unsigned long)GetCurrentProcessId());
    assert(CreateDirectoryA(root, NULL));
#else
    assert(test_copy_text(root, sizeof(root), "/tmp/vlf-adapter-store-XXXXXX"));
    assert(mkdtemp(root) != NULL);
#endif

    pl_vlf_registry_init(&registry);
    set_language(&language);
    set_toolchain(&toolchain);
    set_adapter(&adapter);
    assert(pl_vlf_language_register(&registry, &language) == PL_VLF_OK);
    assert(pl_vlf_toolchain_register(&registry, &toolchain) == PL_VLF_OK);

    {
        static const unsigned char altered_manifest[] = "VLF-MAN2";
        assert(pl_vlf_adapter_install_persistent(
            &registry, &adapter, root, altered_manifest, sizeof(altered_manifest) - 1u,
            signature, sizeof(signature) - 1u, verify_signature, NULL,
            installed_path, sizeof(installed_path)) == PL_VLF_UNTRUSTED);
        assert(registry.adapter_count == 0u);
        assert(installed_path[0] == '\0');
    }

    assert(pl_vlf_adapter_install_persistent(
        &registry, &adapter, root, manifest, sizeof(manifest) - 1u,
        signature, sizeof(signature) - 1u, verify_signature, NULL,
        installed_path, sizeof(installed_path)) == PL_VLF_OK);
    assert(installed_path[0] != '\0');
    assert(test_copy_text(first_installed_path, sizeof(first_installed_path), installed_path));
    assert(registry.adapter_count == 1u);
#if defined(_WIN32)
    assert(GetFileAttributesA(installed_path) != INVALID_FILE_ATTRIBUTES);
#else
    assert(access(first_installed_path, F_OK) == 0);
#endif

    assert(pl_vlf_adapter_install_persistent(
        &registry, &adapter, root, manifest, sizeof(manifest) - 1u,
        signature, sizeof(signature) - 1u, verify_signature, NULL,
        installed_path, sizeof(installed_path)) == PL_VLF_DUPLICATE);
    assert(registry.adapter_count == 1u);

#if defined(_WIN32)
    assert(DeleteFileA(first_installed_path));
    assert(RemoveDirectoryA(root));
#else
    assert(unlink(first_installed_path) == 0);
    assert(rmdir(root) == 0);
#endif
}

static void test_sha256_known_answer(void) {
    char path[PL_VLF_PATH_CAP];
    char digest[PL_VLF_DIGEST_CAP];
    static const unsigned char content[] = {'a', 'b', 'c'};
#if defined(_WIN32)
    char temporary_root[MAX_PATH];
    DWORD root_length = GetTempPathA(MAX_PATH, temporary_root);
    UINT file_length;
    HANDLE file;
    DWORD written = 0u;
    assert(root_length > 0u && root_length < MAX_PATH);
    file_length = GetTempFileNameA(temporary_root, "vlf", 0u, path);
    assert(file_length != 0u);
    file = CreateFileA(path, GENERIC_WRITE, 0u, NULL, CREATE_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL, NULL);
    assert(file != INVALID_HANDLE_VALUE);
    assert(WriteFile(file, content, (DWORD)sizeof(content), &written, NULL));
    assert(written == (DWORD)sizeof(content));
    assert(FlushFileBuffers(file));
    CloseHandle(file);
#else
    int file;
    assert(test_copy_text(path, sizeof(path), "/tmp/vlf-sha256-XXXXXX"));
    file = mkstemp(path);
    assert(file >= 0);
    assert(write(file, content, sizeof(content)) == (ssize_t)sizeof(content));
    assert(fsync(file) == 0);
    assert(close(file) == 0);
#endif
    assert(pl_vlf_toolchain_digest(path, digest) == PL_VLF_OK);
    assert(strcmp(digest,
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0);
#if defined(_WIN32)
    assert(DeleteFileA(path));
#else
    assert(unlink(path) == 0);
#endif
}

static void test_toolchain_discovery_and_status_names(void) {
#if defined(_WIN32)
    static const char *candidates[] = { "cmd.exe" };
#else
    static const char *candidates[] = { "sh" };
#endif
    char path[PL_VLF_PATH_CAP];
    assert(pl_vlf_toolchain_discover(candidates, 1u, path, sizeof(path)) == PL_VLF_OK);
    assert(path[0] != '\0');
    {
        char fingerprint[PL_VLF_DIGEST_CAP];
        assert(pl_vlf_toolchain_digest(path, fingerprint) == PL_VLF_OK);
        assert(strlen(fingerprint) == 64u);
    }

    assert(strcmp(pl_vlf_status_name(PL_VLF_SANDBOX_UNAVAILABLE),
                  "sandbox_unavailable") == 0);
    assert(strcmp(pl_vlf_status_name(PL_VLF_IR_REJECTED), "ir_rejected") == 0);
    assert(pl_vlf_ir_verify(NULL, NULL) == PL_VLF_IR_REJECTED);
}

int main(void) {
    test_registry_rejects_invalid_and_duplicate_entries();
    test_adapter_install_requires_conformance_and_trust();
    test_execution_admission_is_fail_closed();
    test_persistent_adapter_install_is_atomic_and_versioned();
    test_sha256_known_answer();
    test_toolchain_discovery_and_status_names();
    puts("VHS Language Host tests: 6 groups passed");
    return 0;
}
