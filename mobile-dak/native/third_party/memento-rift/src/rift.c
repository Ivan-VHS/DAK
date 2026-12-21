#include "memento/rift.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static size_t bounded_length(const char *value, size_t maximum)
{
    size_t length = 0u;
    if (value == NULL) return maximum + 1u;
    while (length <= maximum && value[length] != '\0') ++length;
    return length;
}

static int valid_text(const char *value, size_t capacity, int allow_empty)
{
    const size_t length = bounded_length(value, capacity - 1u);
    size_t index;
    if (length >= capacity) return 0;
    if (!allow_empty && length == 0u) return 0;
    for (index = 0u; index < length; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        if (ch < 0x20u && ch != '\t' && ch != '\n' && ch != '\r') return 0;
    }
    return 1;
}

static int valid_enum_values(const rift_sticker *sticker)
{
    return sticker->type <= (uint8_t)RIFT_TYPE_ALERT &&
           sticker->status <= (uint8_t)RIFT_STATUS_CRYSTALLIZED;
}

rift_result rift_sticker_validate(const rift_sticker *sticker)
{
    size_t index;
    size_t other;

    if (sticker == NULL) return RIFT_INVALID_ARGUMENT;
    if (!valid_enum_values(sticker) ||
        !valid_text(sticker->id, sizeof(sticker->id), 0) ||
        !valid_text(sticker->title, sizeof(sticker->title), 0) ||
        !valid_text(sticker->body, sizeof(sticker->body), 1) ||
        sticker->priority < 0 || sticker->priority > 10 ||
        sticker->tag_count > RIFT_MAX_TAGS ||
        !isfinite(sticker->mass) || sticker->mass <= 0.0 ||
        !isfinite(sticker->position_x) ||
        !isfinite(sticker->position_y) ||
        sticker->updated_ms < sticker->created_ms) {
        return RIFT_INVALID_STICKER;
    }

    for (index = 0u; index < (size_t)sticker->tag_count; ++index) {
        if (!valid_text(sticker->tags[index], sizeof(sticker->tags[index]), 0)) {
            return RIFT_INVALID_STICKER;
        }
        for (other = index + 1u; other < (size_t)sticker->tag_count; ++other) {
            if (strcmp(sticker->tags[index], sticker->tags[other]) == 0) {
                return RIFT_INVALID_STICKER;
            }
        }
    }
    return RIFT_OK;
}

void rift_workspace_init(rift_workspace *workspace)
{
    if (workspace != NULL) {
        memset(workspace, 0, sizeof(*workspace));
    }
}

const rift_sticker *rift_workspace_find(const rift_workspace *workspace,
                                        const char *sticker_id)
{
    size_t index;
    if (workspace == NULL || sticker_id == NULL || sticker_id[0] == '\0') {
        return NULL;
    }
    for (index = 0u; index < workspace->count; ++index) {
        if (strcmp(workspace->stickers[index].id, sticker_id) == 0) {
            return &workspace->stickers[index];
        }
    }
    return NULL;
}

rift_result rift_workspace_add(rift_workspace *workspace,
                               const rift_sticker *sticker)
{
    rift_result validation;
    if (workspace == NULL || sticker == NULL) return RIFT_INVALID_ARGUMENT;
    validation = rift_sticker_validate(sticker);
    if (validation != RIFT_OK) return validation;
    if (rift_workspace_find(workspace, sticker->id) != NULL) {
        return RIFT_DUPLICATE_ID;
    }
    if (workspace->count >= RIFT_MAX_STICKERS) return RIFT_LIMIT_REACHED;
    workspace->stickers[workspace->count] = *sticker;
    ++workspace->count;
    ++workspace->revision;
    return RIFT_OK;
}

rift_result rift_workspace_replace(rift_workspace *workspace,
                                   const rift_sticker *sticker)
{
    size_t index;
    rift_result validation;
    if (workspace == NULL || sticker == NULL) return RIFT_INVALID_ARGUMENT;
    validation = rift_sticker_validate(sticker);
    if (validation != RIFT_OK) return validation;
    for (index = 0u; index < workspace->count; ++index) {
        if (strcmp(workspace->stickers[index].id, sticker->id) == 0) {
            if (workspace->stickers[index].status == RIFT_STATUS_CRYSTALLIZED) {
                return RIFT_INVALID_TRANSITION;
            }
            workspace->stickers[index] = *sticker;
            ++workspace->revision;
            return RIFT_OK;
        }
    }
    return RIFT_NOT_FOUND;
}

static int transition_allowed(rift_status current, rift_status target)
{
    if (current == RIFT_STATUS_CRYSTALLIZED) return 0;
    if (current == RIFT_STATUS_ACTIVE &&
        (target == RIFT_STATUS_ARCHIVED ||
         target == RIFT_STATUS_CRYSTALLIZED)) return 1;
    if (current == RIFT_STATUS_ARCHIVED &&
        (target == RIFT_STATUS_ACTIVE ||
         target == RIFT_STATUS_CRYSTALLIZED)) return 1;
    return 0;
}

rift_result rift_workspace_transition(rift_workspace *workspace,
                                      const char *sticker_id,
                                      rift_status target,
                                      uint64_t event_time_ms)
{
    size_t index;
    if (workspace == NULL || sticker_id == NULL ||
        target < RIFT_STATUS_ACTIVE || target > RIFT_STATUS_CRYSTALLIZED) {
        return RIFT_INVALID_ARGUMENT;
    }
    for (index = 0u; index < workspace->count; ++index) {
        rift_sticker *sticker = &workspace->stickers[index];
        if (strcmp(sticker->id, sticker_id) != 0) continue;
        if (!transition_allowed((rift_status)sticker->status, target)) {
            return RIFT_INVALID_TRANSITION;
        }
        if (event_time_ms < sticker->updated_ms) return RIFT_INVALID_ARGUMENT;
        sticker->status = (uint8_t)target;
        sticker->updated_ms = event_time_ms;
        ++workspace->revision;
        return RIFT_OK;
    }
    return RIFT_NOT_FOUND;
}

static int contains_folded(const char *text, const char *query)
{
    size_t i;
    size_t j;
    if (query == NULL || query[0] == '\0') return 1;
    if (text == NULL) return 0;
    for (i = 0u; text[i] != '\0'; ++i) {
        for (j = 0u; query[j] != '\0'; ++j) {
            const unsigned char a = (unsigned char)text[i + j];
            const unsigned char b = (unsigned char)query[j];
            if (a == '\0' || tolower(a) != tolower(b)) break;
        }
        if (query[j] == '\0') return 1;
    }
    return 0;
}

static int has_exact_tag(const rift_sticker *sticker, const char *tag)
{
    size_t index;
    if (tag == NULL || tag[0] == '\0') return 1;
    for (index = 0u; index < (size_t)sticker->tag_count; ++index) {
        if (strcmp(sticker->tags[index], tag) == 0) return 1;
    }
    return 0;
}

size_t rift_workspace_query(const rift_workspace *workspace,
                            const rift_query *query,
                            const rift_sticker **output,
                            size_t capacity)
{
    size_t index;
    size_t found = 0u;
    if (workspace == NULL || query == NULL) return 0u;
    for (index = 0u; index < workspace->count; ++index) {
        const rift_sticker *sticker = &workspace->stickers[index];
        if (query->priority_min >= 0 && sticker->priority < query->priority_min) continue;
        if (query->priority_max >= 0 && sticker->priority > query->priority_max) continue;
        if (query->type >= 0 && sticker->type != (uint8_t)query->type) continue;
        if (query->status >= 0 && sticker->status != (uint8_t)query->status) continue;
        if (!has_exact_tag(sticker, query->exact_tag)) continue;
        if (!contains_folded(sticker->title, query->text) &&
            !contains_folded(sticker->body, query->text)) continue;
        if (output != NULL && found < capacity) output[found] = sticker;
        ++found;
    }
    return found;
}

size_t rift_workspace_notifications(const rift_workspace *workspace,
                                    uint64_t now_ms,
                                    uint64_t horizon_ms,
                                    rift_notification *output,
                                    size_t capacity)
{
    size_t index;
    size_t found = 0u;
    uint64_t end_ms = UINT64_MAX - now_ms < horizon_ms
        ? UINT64_MAX : now_ms + horizon_ms;

    if (workspace == NULL) return 0u;
    for (index = 0u; index < workspace->count; ++index) {
        const rift_sticker *sticker = &workspace->stickers[index];
        const int overdue = sticker->due_epoch_ms != 0u &&
                            sticker->due_epoch_ms < now_ms;
        if (sticker->status != RIFT_STATUS_ACTIVE ||
            sticker->due_epoch_ms == 0u ||
            (!overdue && sticker->due_epoch_ms > end_ms)) {
            continue;
        }
        if (output != NULL && found < capacity) {
            rift_notification *item = &output[found];
            memset(item, 0, sizeof(*item));
            (void)snprintf(item->sticker_id, sizeof(item->sticker_id), "%s",
                           sticker->id);
            (void)snprintf(item->title, sizeof(item->title), "%s",
                           sticker->title);
            item->due_epoch_ms = sticker->due_epoch_ms;
            item->computed_at_ms = now_ms;
            item->overdue = (uint8_t)(overdue ? 1u : 0u);
            item->remaining_ms = overdue ? now_ms - sticker->due_epoch_ms
                                         : sticker->due_epoch_ms - now_ms;
            item->urgency = (uint8_t)(overdue ? (sticker->priority >= 8 ? 3u : 2u) : 1u);
        }
        ++found;
    }
    return found;
}

const char *rift_result_name(rift_result result)
{
    switch (result) {
    case RIFT_OK: return "ok";
    case RIFT_INVALID_ARGUMENT: return "invalid-argument";
    case RIFT_INVALID_STICKER: return "invalid-sticker";
    case RIFT_DUPLICATE_ID: return "duplicate-id";
    case RIFT_NOT_FOUND: return "not-found";
    case RIFT_LIMIT_REACHED: return "limit-reached";
    case RIFT_INVALID_TRANSITION: return "invalid-transition";
    case RIFT_BUFFER_TOO_SMALL: return "buffer-too-small";
    case RIFT_IO_ERROR: return "io-error";
    case RIFT_CORRUPT_STORE: return "corrupt-store";
    default: return "unknown";
    }
}
