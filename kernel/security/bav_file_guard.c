#include "bav_file_guard.h"

static void clear_digest(uint8_t digest[DAK_CRYPTO_SHA256_BYTES])
{
    for (size_t index = 0u; index < DAK_CRYPTO_SHA256_BYTES; ++index)
        digest[index] = 0u;
}

static void publish_event(
    dak_bav_file_guard *guard,
    uint32_t operation,
    uint64_t owner_id,
    const char *path,
    const void *bytes,
    size_t byte_count,
    dak_bav_file_guard_verdict verdict,
    const char *matched_rule)
{
    static const uint8_t empty_bytes[1] = {0u};
    uint8_t digest[DAK_CRYPTO_SHA256_BYTES];
    if (guard == NULL || guard->event == NULL ||
        (bytes == NULL && byte_count != 0u)) return;
    clear_digest(digest);
    if (bytes == NULL) bytes = empty_bytes;
    if (dak_crypto_sha256(bytes, byte_count, digest) != DAK_CRYPTO_OK) return;
    guard->event(guard->event_context, operation, owner_id, path, digest,
                 byte_count, verdict, matched_rule);
    clear_digest(digest);
}

dak_bav_bundle_status dak_bav_file_guard_init(
    dak_bav_file_guard *guard,
    dak_bav_bundle_state *bundle,
    dak_bav_file_guard_mode mode,
    size_t max_scan_bytes,
    uint64_t current_epoch)
{
    if (guard == NULL || bundle == NULL ||
        (mode != DAK_BAV_FILE_GUARD_AUDIT &&
         mode != DAK_BAV_FILE_GUARD_PROTECT) ||
        max_scan_bytes == 0u)
        return DAK_BAV_BUNDLE_INVALID_ARGUMENT;
    guard->bundle = bundle;
    guard->event = NULL;
    guard->event_context = NULL;
    guard->current_epoch = current_epoch;
    guard->max_scan_bytes = max_scan_bytes;
    guard->mode = (uint8_t)mode;
    for (size_t index = 0u; index < sizeof(guard->reserved); ++index)
        guard->reserved[index] = 0u;
    return DAK_BAV_BUNDLE_OK;
}

void dak_bav_file_guard_set_epoch(dak_bav_file_guard *guard, uint64_t current_epoch)
{
    if (guard != NULL) guard->current_epoch = current_epoch;
}

void dak_bav_file_guard_set_event_sink(
    dak_bav_file_guard *guard,
    dak_bav_file_guard_event_fn event,
    void *event_context)
{
    if (guard == NULL) return;
    guard->event = event;
    guard->event_context = event_context;
}

dak_bav_file_guard_verdict dak_bav_file_guard_evaluate(
    dak_bav_file_guard *guard,
    uint32_t operation,
    const void *bytes,
    size_t byte_count,
    char matched_rule_id[DAK_BAV_BUNDLE_ID_MAX + 1u])
{
    dak_bav_rule_verdict rule_verdict;
    if (matched_rule_id != NULL) matched_rule_id[0] = '\0';
    if (guard == NULL ||
        (bytes == NULL && byte_count != 0u) ||
        byte_count > guard->max_scan_bytes)
        return DAK_BAV_FILE_GUARD_INDETERMINATE;

    if (!dak_bav_bundle_is_active(guard->bundle, guard->current_epoch)) {
        if (guard->mode == (uint8_t)DAK_BAV_FILE_GUARD_PROTECT &&
            operation == DUCK_VFS_SECURITY_EXECUTE)
            return DAK_BAV_FILE_GUARD_INDETERMINATE;
        return DAK_BAV_FILE_GUARD_INDETERMINATE;
    }

    rule_verdict = dak_bav_bundle_match(
        guard->bundle, bytes, byte_count, guard->current_epoch, matched_rule_id);
    if (rule_verdict == DAK_BAV_RULE_MALICIOUS)
        return DAK_BAV_FILE_GUARD_MALICIOUS;
    if (rule_verdict == DAK_BAV_RULE_SUSPICIOUS)
        return DAK_BAV_FILE_GUARD_SUSPICIOUS;
    return DAK_BAV_FILE_GUARD_ALLOW;
}

int dak_bav_file_guard_vfs_admit(
    void *context,
    uint32_t operation,
    uint64_t owner_id,
    const char *path,
    const void *bytes,
    size_t byte_count)
{
    dak_bav_file_guard *guard = (dak_bav_file_guard *)context;
    dak_bav_file_guard_verdict verdict;
    char matched_rule[DAK_BAV_BUNDLE_ID_MAX + 1u];
    (void)owner_id;
    (void)path;

    verdict = dak_bav_file_guard_evaluate(
        guard, operation, bytes, byte_count, matched_rule);
    if (guard == NULL) return 0;
    if (verdict == DAK_BAV_FILE_GUARD_MALICIOUS ||
        (verdict == DAK_BAV_FILE_GUARD_SUSPICIOUS &&
         operation == DUCK_VFS_SECURITY_EXECUTE) ||
        (verdict == DAK_BAV_FILE_GUARD_INDETERMINATE &&
         guard->mode == (uint8_t)DAK_BAV_FILE_GUARD_PROTECT &&
         operation == DUCK_VFS_SECURITY_EXECUTE)) {
        publish_event(guard, operation, owner_id, path, bytes, byte_count,
                      verdict, matched_rule);
        return 0;
    }
    return 1;
}

void dak_bav_file_guard_vfs_observe(
    void *context,
    uint32_t operation,
    uint64_t owner_id,
    uint64_t inode,
    const char *path,
    const void *bytes,
    size_t byte_count)
{
    dak_bav_file_guard *guard = (dak_bav_file_guard *)context;
    char matched_rule[DAK_BAV_BUNDLE_ID_MAX + 1u];
    dak_bav_file_guard_verdict verdict;
    (void)inode;
    if (guard == NULL) return;
    verdict = dak_bav_file_guard_evaluate(
        guard, operation, bytes, byte_count, matched_rule);
    publish_event(guard, operation, owner_id, path, bytes, byte_count,
                  verdict, matched_rule);
}
