#ifndef PYTYLIKI_THEORY_EVIDENCE_H
#define PYTYLIKI_THEORY_EVIDENCE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_TE_ABI_VERSION 1u
#define PL_TE_MAX_SOURCES 256u
#define PL_TE_MAX_PREFIXES 16u
#define PL_TE_PATH_MAX 768u
#define PL_TE_PREFIX_MAX 128u
#define PL_TE_REPOSITORY_MAX 128u
#define PL_TE_MAX_SOURCE_BYTES (4u * 1024u * 1024u)
#define PL_TE_MAX_TOTAL_BYTES (16u * 1024u * 1024u)
#define PL_TE_SHA256_HEX_SIZE 65u

typedef enum {
    PL_TE_OK = 0,
    PL_TE_INVALID = -1,
    PL_TE_CAPACITY = -2,
    PL_TE_LIMIT = -3,
    PL_TE_SEALED = -4,
    PL_TE_INTEGRITY = -5
} pl_te_status;

typedef struct {
    char path[PL_TE_PATH_MAX];
    const unsigned char *content;
    size_t content_size;
    char sha256[PL_TE_SHA256_HEX_SIZE];
} pl_te_source;

typedef struct {
    uint32_t abi_version;
    uint32_t sealed;
    char repository[PL_TE_REPOSITORY_MAX];
    char revision[PL_TE_SHA256_HEX_SIZE];
    size_t allowed_prefix_count;
    char allowed_prefixes[PL_TE_MAX_PREFIXES][PL_TE_PREFIX_MAX];
    size_t source_count;
    size_t total_bytes;
    char snapshot_sha256[PL_TE_SHA256_HEX_SIZE];
    pl_te_source sources[PL_TE_MAX_SOURCES];
} pl_te_snapshot;

/*
 * Begin a caller-owned snapshot envelope for one immutable repository
 * revision. Allowed prefixes must be repository-relative directory prefixes
 * ending in '/'. This layer performs no filesystem, network, process or Git
 * access; the host adapter must read bytes from the frozen revision using its
 * own root/symlink-safe, read-only file capability.
 */
pl_te_status pl_te_snapshot_begin(
    pl_te_snapshot *snapshot,
    const char *repository,
    const char *revision,
    const char *const *allowed_prefixes,
    size_t allowed_prefix_count
);

/*
 * Add borrowed source bytes from an allow-listed path. The bytes must remain
 * available and immutable until the snapshot is no longer used. The snapshot
 * stores only the pointer, byte count and SHA-256; verify() re-hashes bytes to
 * detect changes. No source is opened or modified by this API.
 */
pl_te_status pl_te_snapshot_add_source(
    pl_te_snapshot *snapshot,
    const char *relative_path,
    const void *content,
    size_t content_size
);

/* Sort paths canonically and seal the content-addressed manifest. */
pl_te_status pl_te_snapshot_seal(pl_te_snapshot *snapshot);

/* Re-hash every borrowed source and the manifest chain. */
pl_te_status pl_te_snapshot_verify(const pl_te_snapshot *snapshot);

const char *pl_te_status_name(pl_te_status status);

/*
 * Emit deterministic JSON. Returns required bytes including NUL; returns zero
 * for an invalid or unsealed snapshot. A NULL output queries the required size.
 * An undersized output buffer is left untouched.
 */
size_t pl_te_snapshot_json(
    const pl_te_snapshot *snapshot,
    char *output,
    size_t capacity
);

#ifdef __cplusplus
}
#endif
#endif
