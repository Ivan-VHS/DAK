#include "theory_evidence.h"

#include "processor_evidence.h"
#include "project_path_policy.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static size_t bounded_length(const char *value, size_t capacity) {
    size_t length = 0u;
    if (value == NULL) return capacity;
    while (length < capacity && value[length] != '\0') ++length;
    return length;
}

static int valid_revision(const char *revision) {
    size_t length;
    size_t index;

    length = bounded_length(revision, PL_TE_SHA256_HEX_SIZE);
    if (length != 40u && length != 64u) return 0;

    for (index = 0u; index < length; ++index) {
        const char value = revision[index];
        if (!((value >= '0' && value <= '9') ||
              (value >= 'a' && value <= 'f'))) return 0;
    }
    return 1;
}

static int valid_repository(const char *repository) {
    size_t length;
    size_t index;
    size_t slash_count = 0u;
    size_t segment_start = 0u;

    length = bounded_length(repository, PL_TE_REPOSITORY_MAX);
    if (length < 3u || length >= PL_TE_REPOSITORY_MAX) return 0;

    for (index = 0u; index <= length; ++index) {
        const unsigned char value = (unsigned char)repository[index];
        if (index == length || value == '/') {
            const size_t segment_length = index - segment_start;
            if (segment_length == 0u || segment_length > 64u) return 0;
            if (segment_length == 1u && repository[segment_start] == '.') return 0;
            if (segment_length == 2u && repository[segment_start] == '.' &&
                repository[segment_start + 1u] == '.') return 0;
            segment_start = index + 1u;
            if (index < length) ++slash_count;
            continue;
        }

        if (!((value >= 'a' && value <= 'z') ||
              (value >= 'A' && value <= 'Z') ||
              (value >= '0' && value <= '9') ||
              value == '-' || value == '_' || value == '.')) return 0;
    }
    return slash_count == 1u;
}

static int valid_prefix(const char *prefix) {
    size_t length;
    char directory[PL_TE_PREFIX_MAX];

    length = bounded_length(prefix, PL_TE_PREFIX_MAX);
    if (length < 2u || length >= PL_TE_PREFIX_MAX ||
        prefix[length - 1u] != '/') return 0;

    memcpy(directory, prefix, length - 1u);
    directory[length - 1u] = '\0';
    return pl_project_path_validate(directory) == PL_PROJECT_PATH_VALID;
}

static int path_is_allowed(const pl_te_snapshot *snapshot, const char *path) {
    size_t index;

    if (snapshot == NULL || path == NULL ||
        snapshot->allowed_prefix_count == 0u ||
        snapshot->allowed_prefix_count > PL_TE_MAX_PREFIXES) return 0;
    for (index = 0u; index < snapshot->allowed_prefix_count; ++index) {
        const char *prefix = snapshot->allowed_prefixes[index];
        const size_t prefix_length = bounded_length(prefix, PL_TE_PREFIX_MAX);
        if (prefix_length == 0u || prefix_length >= PL_TE_PREFIX_MAX) return 0;
        if (strncmp(path, prefix, prefix_length) == 0) return 1;
    }
    return 0;
}

static void sort_sources(pl_te_snapshot *snapshot) {
    size_t index;

    for (index = 1u; index < snapshot->source_count; ++index) {
        pl_te_source current = snapshot->sources[index];
        size_t position = index;

        while (position > 0u &&
               strcmp(snapshot->sources[position - 1u].path, current.path) > 0) {
            snapshot->sources[position] = snapshot->sources[position - 1u];
            --position;
        }
        snapshot->sources[position] = current;
    }
}

static int hash_manifest(const pl_te_snapshot *snapshot,
                         char output[PL_TE_SHA256_HEX_SIZE]) {
    char canonical[PL_TE_PATH_MAX + 256u];
    char previous[PL_TE_SHA256_HEX_SIZE];
    int length;
    size_t index;

    length = snprintf(canonical, sizeof canonical,
        "pytyliki.theory-evidence.snapshot.v1|%s|%s|%zu",
        snapshot->repository, snapshot->revision, snapshot->source_count);
    if (length < 0 || (size_t)length >= sizeof canonical ||
        pl_tr_sha256_hex(canonical, (size_t)length, previous) != 0) return -1;

    for (index = 0u; index < snapshot->source_count; ++index) {
        const pl_te_source *entry = &snapshot->sources[index];

        length = snprintf(canonical, sizeof canonical,
            "pytyliki.theory-evidence.source.v1|%zu|%s|%s|%zu|%s",
            index + 1u, previous, entry->path, entry->content_size, entry->sha256);
        if (length < 0 || (size_t)length >= sizeof canonical ||
            pl_tr_sha256_hex(canonical, (size_t)length, previous) != 0) return -1;
    }

    memcpy(output, previous, PL_TE_SHA256_HEX_SIZE);
    return 0;
}

pl_te_status pl_te_snapshot_begin(
    pl_te_snapshot *snapshot,
    const char *repository,
    const char *revision,
    const char *const *allowed_prefixes,
    size_t allowed_prefix_count
) {
    size_t index;

    if (snapshot == NULL || !valid_repository(repository) ||
        !valid_revision(revision) || allowed_prefixes == NULL ||
        allowed_prefix_count == 0u) return PL_TE_INVALID;
    if (allowed_prefix_count > PL_TE_MAX_PREFIXES) return PL_TE_CAPACITY;

    memset(snapshot, 0, sizeof(*snapshot));
    snapshot->abi_version = PL_TE_ABI_VERSION;
    memcpy(snapshot->repository, repository, strlen(repository) + 1u);
    memcpy(snapshot->revision, revision, strlen(revision) + 1u);

    for (index = 0u; index < allowed_prefix_count; ++index) {
        size_t prior;
        const size_t length = allowed_prefixes[index] == NULL
            ? 0u : bounded_length(allowed_prefixes[index], PL_TE_PREFIX_MAX);

        if (!valid_prefix(allowed_prefixes[index])) {
            memset(snapshot, 0, sizeof(*snapshot));
            return PL_TE_INVALID;
        }
        for (prior = 0u; prior < index; ++prior) {
            if (strcmp(snapshot->allowed_prefixes[prior],
                       allowed_prefixes[index]) == 0) {
                memset(snapshot, 0, sizeof(*snapshot));
                return PL_TE_INVALID;
            }
        }
        memcpy(snapshot->allowed_prefixes[index],
               allowed_prefixes[index], length + 1u);
    }
    snapshot->allowed_prefix_count = allowed_prefix_count;
    return PL_TE_OK;
}

pl_te_status pl_te_snapshot_add_source(
    pl_te_snapshot *snapshot,
    const char *relative_path,
    const void *content,
    size_t content_size
) {
    pl_te_source candidate;
    size_t path_length;
    size_t index;

    if (snapshot == NULL || snapshot->abi_version != PL_TE_ABI_VERSION ||
        relative_path == NULL || (content == NULL && content_size != 0u))
        return PL_TE_INVALID;
    if (snapshot->sealed != 0u) return PL_TE_SEALED;
    if (snapshot->source_count >= PL_TE_MAX_SOURCES) return PL_TE_CAPACITY;
    if (snapshot->allowed_prefix_count == 0u ||
        snapshot->allowed_prefix_count > PL_TE_MAX_PREFIXES) return PL_TE_INVALID;
    if (snapshot->total_bytes > PL_TE_MAX_TOTAL_BYTES ||
        content_size > PL_TE_MAX_SOURCE_BYTES ||
        content_size > PL_TE_MAX_TOTAL_BYTES - snapshot->total_bytes)
        return PL_TE_LIMIT;

    path_length = bounded_length(relative_path, PL_TE_PATH_MAX);
    if (path_length == 0u || path_length >= PL_TE_PATH_MAX ||
        pl_project_path_validate(relative_path) != PL_PROJECT_PATH_VALID ||
        !path_is_allowed(snapshot, relative_path)) return PL_TE_INVALID;

    for (index = 0u; index < snapshot->source_count; ++index) {
        if (strcmp(snapshot->sources[index].path, relative_path) == 0)
            return PL_TE_INVALID;
    }

    memset(&candidate, 0, sizeof candidate);
    memcpy(candidate.path, relative_path, path_length + 1u);
    candidate.content = (const unsigned char *)content;
    candidate.content_size = content_size;
    if (pl_tr_sha256_hex(content, content_size, candidate.sha256) != 0)
        return PL_TE_INVALID;

    snapshot->sources[snapshot->source_count] = candidate;
    snapshot->source_count++;
    snapshot->total_bytes += content_size;
    return PL_TE_OK;
}

pl_te_status pl_te_snapshot_seal(pl_te_snapshot *snapshot) {
    size_t total = 0u;

    if (snapshot == NULL || snapshot->abi_version != PL_TE_ABI_VERSION ||
        snapshot->source_count > PL_TE_MAX_SOURCES ||
        snapshot->allowed_prefix_count == 0u ||
        snapshot->allowed_prefix_count > PL_TE_MAX_PREFIXES ||
        snapshot->total_bytes > PL_TE_MAX_TOTAL_BYTES)
        return PL_TE_INVALID;
    if (snapshot->sealed != 0u) return PL_TE_SEALED;
    if (snapshot->source_count == 0u) return PL_TE_INVALID;

    sort_sources(snapshot);
    {
        size_t index;
        for (index = 0u; index < snapshot->source_count; ++index) {
            const pl_te_source *entry = &snapshot->sources[index];
            char digest[PL_TE_SHA256_HEX_SIZE];

            if (bounded_length(entry->path, PL_TE_PATH_MAX) >= PL_TE_PATH_MAX ||
                !path_is_allowed(snapshot, entry->path) ||
                pl_project_path_validate(entry->path) != PL_PROJECT_PATH_VALID ||
                (entry->content == NULL && entry->content_size != 0u) ||
                pl_tr_sha256_hex(entry->content, entry->content_size, digest) != 0 ||
                strcmp(digest, entry->sha256) != 0 ||
                (index > 0u &&
                 strcmp(snapshot->sources[index - 1u].path, entry->path) >= 0))
                return PL_TE_INTEGRITY;
            if (entry->content_size > PL_TE_MAX_TOTAL_BYTES - total)
                return PL_TE_LIMIT;
            total += entry->content_size;
        }
    }

    if (total != snapshot->total_bytes ||
        hash_manifest(snapshot, snapshot->snapshot_sha256) != 0)
        return PL_TE_INTEGRITY;

    snapshot->sealed = 1u;
    return PL_TE_OK;
}

pl_te_status pl_te_snapshot_verify(const pl_te_snapshot *snapshot) {
    size_t total = 0u;
    size_t index;
    char digest[PL_TE_SHA256_HEX_SIZE];

    if (snapshot == NULL || snapshot->abi_version != PL_TE_ABI_VERSION ||
        snapshot->sealed != 1u || !valid_repository(snapshot->repository) ||
        !valid_revision(snapshot->revision) ||
        snapshot->source_count == 0u ||
        snapshot->source_count > PL_TE_MAX_SOURCES ||
        snapshot->allowed_prefix_count == 0u ||
        snapshot->allowed_prefix_count > PL_TE_MAX_PREFIXES)
        return PL_TE_INVALID;

    for (index = 0u; index < snapshot->allowed_prefix_count; ++index) {
        if (!valid_prefix(snapshot->allowed_prefixes[index])) return PL_TE_INTEGRITY;
    }

    for (index = 0u; index < snapshot->source_count; ++index) {
        const pl_te_source *entry = &snapshot->sources[index];

        if (entry->path[0] == '\0' ||
            bounded_length(entry->path, PL_TE_PATH_MAX) >= PL_TE_PATH_MAX ||
            pl_project_path_validate(entry->path) != PL_PROJECT_PATH_VALID ||
            !path_is_allowed(snapshot, entry->path) ||
            (entry->content == NULL && entry->content_size != 0u) ||
            entry->content_size > PL_TE_MAX_SOURCE_BYTES ||
            pl_tr_sha256_hex(entry->content, entry->content_size, digest) != 0 ||
            strcmp(digest, entry->sha256) != 0 ||
            (index > 0u &&
             strcmp(snapshot->sources[index - 1u].path, entry->path) >= 0))
            return PL_TE_INTEGRITY;

        if (entry->content_size > PL_TE_MAX_TOTAL_BYTES - total)
            return PL_TE_LIMIT;
        total += entry->content_size;
    }

    if (total != snapshot->total_bytes ||
        total > PL_TE_MAX_TOTAL_BYTES ||
        hash_manifest(snapshot, digest) != 0 ||
        strcmp(digest, snapshot->snapshot_sha256) != 0)
        return PL_TE_INTEGRITY;

    return PL_TE_OK;
}

const char *pl_te_status_name(pl_te_status status) {
    switch (status) {
    case PL_TE_OK: return "ok";
    case PL_TE_INVALID: return "invalid";
    case PL_TE_CAPACITY: return "capacity";
    case PL_TE_LIMIT: return "limit";
    case PL_TE_SEALED: return "sealed";
    case PL_TE_INTEGRITY: return "integrity";
    default: return "unknown";
    }
}

static int append_format(char *output, size_t capacity, size_t *offset,
                         const char *format, ...) {
    va_list arguments;
    int written;
    size_t remaining = 0u;
    char *destination = NULL;

    if (offset == NULL || format == NULL) return -1;
    if (output != NULL) {
        if (*offset > capacity) return -1;
        remaining = capacity - *offset;
        destination = output + *offset;
    }

    va_start(arguments, format);
    written = vsnprintf(destination, remaining, format, arguments);
    va_end(arguments);
    if (written < 0 || (size_t)written > SIZE_MAX - *offset) return -1;
    if (output != NULL && (size_t)written >= remaining) return -1;
    *offset += (size_t)written;
    return 0;
}

static size_t render_json(const pl_te_snapshot *snapshot,
                          char *output, size_t capacity) {
    size_t offset = 0u;
    size_t index;

    if (append_format(output, capacity, &offset,
        "{\"schema\":\"pytyliki.theory-evidence.snapshot.v1\","
        "\"capability\":\"read_only\",\"repository\":\"%s\","
        "\"revision\":\"%s\",\"file_count\":%zu,\"total_bytes\":%zu,"
        "\"snapshot_sha256\":\"%s\",\"sources\":[",
        snapshot->repository, snapshot->revision, snapshot->source_count,
        snapshot->total_bytes, snapshot->snapshot_sha256) != 0) return 0u;

    for (index = 0u; index < snapshot->source_count; ++index) {
        const pl_te_source *entry = &snapshot->sources[index];
        if (append_format(output, capacity, &offset,
            "%s{\"path\":\"%s\",\"byte_size\":%zu,\"sha256\":\"%s\"}",
            index == 0u ? "" : ",", entry->path, entry->content_size,
            entry->sha256) != 0) return 0u;
    }

    if (append_format(output, capacity, &offset, "]}\n") != 0) return 0u;
    return offset + 1u;
}

size_t pl_te_snapshot_json(const pl_te_snapshot *snapshot,
                           char *output, size_t capacity) {
    size_t required;

    if ((output == NULL && capacity != 0u) ||
        pl_te_snapshot_verify(snapshot) != PL_TE_OK) return 0u;

    required = render_json(snapshot, NULL, 0u);
    if (required == 0u || output == NULL) return required;
    if (capacity < required) return required;

    return render_json(snapshot, output, capacity);
}
