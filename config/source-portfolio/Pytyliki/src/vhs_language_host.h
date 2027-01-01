#ifndef PYTYLIKI_VHS_LANGUAGE_HOST_H
#define PYTYLIKI_VHS_LANGUAGE_HOST_H

#include <stddef.h>
#include <stdint.h>
#include "vhs_ir_verify.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PL_VLF_ABI_VERSION 1u
#define PL_VLF_MAX_LANGUAGES 32u
#define PL_VLF_MAX_TOOLCHAINS 48u
#define PL_VLF_MAX_ADAPTERS 64u
#define PL_VLF_MAX_EXTENSIONS 8u
#define PL_VLF_MAX_ARGUMENTS 32u
#define PL_VLF_MAX_RUNTIME_PATHS 8u
#define PL_VLF_ID_CAP 64u
#define PL_VLF_NAME_CAP 96u
#define PL_VLF_VERSION_CAP 32u
#define PL_VLF_PATH_CAP 768u
#define PL_VLF_DIGEST_CAP 65u
#define PL_VLF_SIGNATURE_CAP 512u
#define PL_VLF_DIAGNOSTIC_CAP 192u

typedef enum {
    PL_VLF_OK = 0,
    PL_VLF_INVALID_ARGUMENT = 1,
    PL_VLF_UNSUPPORTED_ABI = 2,
    PL_VLF_LIMIT_EXCEEDED = 3,
    PL_VLF_DUPLICATE = 4,
    PL_VLF_NOT_FOUND = 5,
    PL_VLF_UNTRUSTED = 6,
    PL_VLF_CONFORMANCE_REQUIRED = 7,
    PL_VLF_CAPABILITY_DENIED = 8,
    PL_VLF_BUDGET_DENIED = 9,
    PL_VLF_SANDBOX_UNAVAILABLE = 10,
    PL_VLF_PROCESS_FAILED = 11,
    PL_VLF_PROCESS_TIMEOUT = 12,
    PL_VLF_IO_ERROR = 13,
    PL_VLF_IR_REJECTED = 14
} pl_vlf_status;

typedef enum {
    PL_VLF_ADAPTER_CATALOGUED = 1,
    PL_VLF_ADAPTER_PROFILED = 2,
    PL_VLF_ADAPTER_VERIFIED = 3,
    PL_VLF_ADAPTER_DISABLED = 4
} pl_vlf_adapter_state;

typedef enum {
    PL_VLF_FRONTEND_COMPILER = 1,
    PL_VLF_FRONTEND_INTERPRETER = 2,
    PL_VLF_FRONTEND_WASM = 3,
    PL_VLF_FRONTEND_DATA_ONLY = 4
} pl_vlf_frontend_kind;

enum {
    PL_VLF_CAP_PROCESS_SPAWN = UINT64_C(1) << 0,
    PL_VLF_CAP_PROCESS_CANCEL = UINT64_C(1) << 1,
    PL_VLF_CAP_WORKSPACE_READ = UINT64_C(1) << 2,
    PL_VLF_CAP_WORKSPACE_WRITE = UINT64_C(1) << 3,
    PL_VLF_CAP_CHILD_PROCESS_SPAWN = UINT64_C(1) << 4
};

enum {
    PL_VLF_EFFECT_FILE_READ = UINT64_C(1) << 0,
    PL_VLF_EFFECT_FILE_WRITE = UINT64_C(1) << 1,
    PL_VLF_EFFECT_PROCESS = UINT64_C(1) << 2,
    PL_VLF_EFFECT_NETWORK = UINT64_C(1) << 3,
    PL_VLF_EFFECT_CLOCK = UINT64_C(1) << 4,
    PL_VLF_EFFECT_DEVICE = UINT64_C(1) << 5,
    PL_VLF_EFFECT_UNSAFE = UINT64_C(1) << 6
};

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    char id[PL_VLF_ID_CAP];
    char display_name[PL_VLF_NAME_CAP];
    uint32_t extension_count;
    char extensions[PL_VLF_MAX_EXTENSIONS][16];
    uint64_t max_source_bytes;
} pl_vlf_language_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    char id[PL_VLF_ID_CAP];
    char absolute_path[PL_VLF_PATH_CAP];
    char version[PL_VLF_VERSION_CAP];
    char executable_digest[PL_VLF_DIGEST_CAP];
    uint32_t available;
    uint32_t reserved;
} pl_vlf_toolchain_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    char id[PL_VLF_ID_CAP];
    char language_id[PL_VLF_ID_CAP];
    char version[PL_VLF_VERSION_CAP];
    char toolchain_id[PL_VLF_ID_CAP];
    char manifest_digest[PL_VLF_DIGEST_CAP];
    uint32_t frontend_kind;
    uint32_t state;
    uint64_t declared_effects;
    uint64_t required_capabilities;
    uint64_t max_source_bytes;
    uint64_t max_memory_bytes;
    uint64_t max_steps;
    uint64_t max_wall_time_ms;
    uint32_t positive_cases;
    uint32_t negative_cases;
    uint32_t boundary_cases;
    uint32_t conformance_passed;
    uint32_t network_denied;
    uint32_t signature_verified;
    uint32_t reserved;
} pl_vlf_adapter_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t language_count;
    uint32_t toolchain_count;
    uint32_t adapter_count;
    uint32_t reserved;
    pl_vlf_language_v1 languages[PL_VLF_MAX_LANGUAGES];
    pl_vlf_toolchain_v1 toolchains[PL_VLF_MAX_TOOLCHAINS];
    pl_vlf_adapter_v1 adapters[PL_VLF_MAX_ADAPTERS];
} pl_vlf_registry_v1;

typedef int (*pl_vlf_signature_verifier_fn)(
    const unsigned char *manifest,
    size_t manifest_size,
    const unsigned char *signature,
    size_t signature_size,
    const char *expected_manifest_digest,
    void *context
);

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    char adapter_id[PL_VLF_ID_CAP];
    const char *sandbox_directory;
    const char *const *arguments;
    uint32_t argument_count;
    const char *const *runtime_readonly_paths;
    uint32_t runtime_path_count;
    uint64_t requested_effects;
    uint64_t granted_capabilities;
    uint64_t memory_limit_bytes;
    uint64_t step_budget;
    uint64_t wall_time_limit_ms;
    uint32_t explicit_user_consent;
    uint32_t require_network_denied;
} pl_vlf_execution_request_v1;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t status;
    uint32_t exit_code;
    uint64_t elapsed_time_ms;
    char diagnostic[PL_VLF_DIAGNOSTIC_CAP];
} pl_vlf_execution_result_v1;

pl_vlf_status pl_vlf_ir_verify(const pl_vhs_ir_module_v1 *module,
                                  pl_vhs_ir_diagnostic_v1 *diagnostic);

void pl_vlf_registry_init(pl_vlf_registry_v1 *registry);
pl_vlf_status pl_vlf_language_register(pl_vlf_registry_v1 *registry,
                                       const pl_vlf_language_v1 *language);
pl_vlf_status pl_vlf_toolchain_digest(const char *absolute_path,
                                      char out_digest[PL_VLF_DIGEST_CAP]);
pl_vlf_status pl_vlf_toolchain_register(pl_vlf_registry_v1 *registry,
                                        const pl_vlf_toolchain_v1 *toolchain);
pl_vlf_status pl_vlf_adapter_install(
    pl_vlf_registry_v1 *registry,
    const pl_vlf_adapter_v1 *adapter,
    const unsigned char *canonical_manifest,
    size_t manifest_size,
    const unsigned char *signature,
    size_t signature_size,
    pl_vlf_signature_verifier_fn verify_signature,
    void *verifier_context
);
pl_vlf_status pl_vlf_adapter_install_persistent(
    pl_vlf_registry_v1 *registry,
    const pl_vlf_adapter_v1 *adapter,
    const char *registry_directory,
    const unsigned char *canonical_manifest,
    size_t manifest_size,
    const unsigned char *signature,
    size_t signature_size,
    pl_vlf_signature_verifier_fn verify_signature,
    void *verifier_context,
    char *installed_path,
    size_t installed_path_capacity
);
pl_vlf_status pl_vlf_adapter_resolve(const pl_vlf_registry_v1 *registry,
                                     const char *adapter_id,
                                     pl_vlf_adapter_v1 *out_adapter,
                                     pl_vlf_toolchain_v1 *out_toolchain);
pl_vlf_status pl_vlf_toolchain_discover(const char *const *candidates,
                                        size_t candidate_count,
                                        char *resolved_path,
                                        size_t resolved_path_capacity);
pl_vlf_status pl_vlf_execution_admit(const pl_vlf_registry_v1 *registry,
                                     const pl_vlf_execution_request_v1 *request,
                                     pl_vlf_adapter_v1 *out_adapter,
                                     pl_vlf_toolchain_v1 *out_toolchain);
pl_vlf_status pl_vlf_execute(const pl_vlf_registry_v1 *registry,
                             const pl_vlf_execution_request_v1 *request,
                             pl_vlf_execution_result_v1 *result);
const char *pl_vlf_status_name(pl_vlf_status status);

#ifdef __cplusplus
}
#endif

#endif
