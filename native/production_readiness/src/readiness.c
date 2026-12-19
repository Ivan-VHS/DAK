#include "dak/production_readiness.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DAK_READINESS_ROW_CAP 2048U
#define DAK_READINESS_FIELD_COUNT 5U
#define DAK_READINESS_EVIDENCE_FIELD_COUNT 7U

static void set_error(char *error, size_t capacity, const char *message)
{
    if (error == NULL || capacity == 0U) {
        return;
    }
    (void)snprintf(error, capacity, "%s", message != NULL ? message : "unknown-error");
}

static void trim_line_end(char *line)
{
    size_t length;

    if (line == NULL) {
        return;
    }
    length = strlen(line);
    while (length > 0U && (line[length - 1U] == '\n' || line[length - 1U] == '\r')) {
        line[length - 1U] = '\0';
        --length;
    }
}

static int split_fields(char *line, char **fields, size_t expected,
                        char *error, size_t error_capacity)
{
    size_t count = 1U;
    char *cursor;

    if (line == NULL || fields == NULL || expected == 0U) {
        set_error(error, error_capacity, "invalid-row-input");
        return -1;
    }

    trim_line_end(line);
    fields[0] = line;
    for (cursor = line; *cursor != '\0'; ++cursor) {
        if (*cursor == '\t') {
            *cursor = '\0';
            if (count >= expected) {
                set_error(error, error_capacity, "too-many-fields");
                return -1;
            }
            fields[count] = cursor + 1;
            ++count;
        }
    }

    if (count != expected) {
        set_error(error, error_capacity, "wrong-field-count");
        return -1;
    }
    return 0;
}

static int copy_field(char *destination, size_t capacity, const char *source,
                      char *error, size_t error_capacity)
{
    size_t length;

    if (destination == NULL || source == NULL || capacity == 0U) {
        set_error(error, error_capacity, "invalid-field-buffer");
        return -1;
    }
    length = strlen(source);
    if (length == 0U) {
        set_error(error, error_capacity, "empty-required-field");
        return -1;
    }
    if (length >= capacity) {
        set_error(error, error_capacity, "field-too-long");
        return -1;
    }
    (void)memcpy(destination, source, length + 1U);
    return 0;
}

static int parse_unsigned(const char *text, unsigned int *value,
                          char *error, size_t error_capacity)
{
    char *end = NULL;
    const char *digit;
    unsigned long parsed;

    if (text == NULL || value == NULL || *text == '\0') {
        set_error(error, error_capacity, "invalid-unsigned-integer");
        return -1;
    }
    for (digit = text; *digit != '\0'; ++digit) {
        if (*digit < '0' || *digit > '9') {
            set_error(error, error_capacity, "invalid-unsigned-integer");
            return -1;
        }
    }
    errno = 0;
    parsed = strtoul(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' || parsed > 4294967295UL) {
        set_error(error, error_capacity, "unsigned-integer-out-of-range");
        return -1;
    }
    *value = (unsigned int)parsed;
    return 0;
}

static int scope_from_text(const char *text, dak_readiness_scope *scope)
{
    if (text == NULL || scope == NULL) {
        return -1;
    }
    if (strcmp(text, "OS") == 0) {
        *scope = DAK_READINESS_SCOPE_OS;
    } else if (strcmp(text, "APP") == 0) {
        *scope = DAK_READINESS_SCOPE_APP;
    } else if (strcmp(text, "BOTH") == 0) {
        *scope = DAK_READINESS_SCOPE_BOTH;
    } else {
        return -1;
    }
    return 0;
}

static int profile_from_text(const char *text, dak_readiness_profile *profile)
{
    if (text == NULL || profile == NULL) {
        return -1;
    }
    if (strcmp(text, "os") == 0) {
        *profile = DAK_READINESS_PROFILE_OS;
    } else if (strcmp(text, "app") == 0) {
        *profile = DAK_READINESS_PROFILE_APP;
    } else {
        return -1;
    }
    return 0;
}

static int status_from_text(const char *text, dak_readiness_status *status)
{
    if (text == NULL || status == NULL) {
        return -1;
    }
    if (strcmp(text, "planned") == 0) {
        *status = DAK_READINESS_STATUS_PLANNED;
    } else if (strcmp(text, "partial") == 0) {
        *status = DAK_READINESS_STATUS_PARTIAL;
    } else if (strcmp(text, "verified") == 0) {
        *status = DAK_READINESS_STATUS_VERIFIED;
    } else if (strcmp(text, "blocked") == 0) {
        *status = DAK_READINESS_STATUS_BLOCKED;
    } else {
        return -1;
    }
    return 0;
}

int dak_readiness_parse_catalog_row(const char *line,
                                    dak_readiness_item *item,
                                    char *error,
                                    size_t error_capacity)
{
    char buffer[DAK_READINESS_ROW_CAP];
    char *fields[DAK_READINESS_FIELD_COUNT];
    size_t length;

    if (line == NULL || item == NULL) {
        set_error(error, error_capacity, "invalid-catalog-row-input");
        return -1;
    }
    length = strlen(line);
    if (length >= sizeof(buffer)) {
        set_error(error, error_capacity, "catalog-row-too-long");
        return -1;
    }
    (void)memcpy(buffer, line, length + 1U);

    if (split_fields(buffer, fields, DAK_READINESS_FIELD_COUNT, error, error_capacity) != 0) {
        return -1;
    }
    (void)memset(item, 0, sizeof(*item));
    if (parse_unsigned(fields[0], &item->id, error, error_capacity) != 0 ||
        parse_unsigned(fields[1], &item->section_id, error, error_capacity) != 0) {
        return -1;
    }
    if (item->id == 0U || item->section_id == 0U) {
        set_error(error, error_capacity, "catalog-identifiers-must-be-positive");
        return -1;
    }
    if (scope_from_text(fields[3], &item->scope) != 0) {
        set_error(error, error_capacity, "unknown-catalog-scope");
        return -1;
    }
    if (copy_field(item->section_title, sizeof(item->section_title), fields[2],
                   error, error_capacity) != 0 ||
        copy_field(item->description, sizeof(item->description), fields[4],
                   error, error_capacity) != 0) {
        return -1;
    }
    return 0;
}

int dak_readiness_parse_evidence_row(const char *line,
                                     dak_readiness_evidence *evidence,
                                     char *error,
                                     size_t error_capacity)
{
    char buffer[DAK_READINESS_ROW_CAP];
    char *fields[DAK_READINESS_EVIDENCE_FIELD_COUNT];
    size_t length;

    if (line == NULL || evidence == NULL) {
        set_error(error, error_capacity, "invalid-evidence-row-input");
        return -1;
    }
    length = strlen(line);
    if (length >= sizeof(buffer)) {
        set_error(error, error_capacity, "evidence-row-too-long");
        return -1;
    }
    (void)memcpy(buffer, line, length + 1U);

    if (split_fields(buffer, fields, DAK_READINESS_EVIDENCE_FIELD_COUNT,
                     error, error_capacity) != 0) {
        return -1;
    }
    (void)memset(evidence, 0, sizeof(*evidence));
    if (parse_unsigned(fields[0], &evidence->item_id, error, error_capacity) != 0 ||
        evidence->item_id == 0U) {
        set_error(error, error_capacity, "evidence-item-id-invalid");
        return -1;
    }
    if (profile_from_text(fields[1], &evidence->profile) != 0) {
        set_error(error, error_capacity, "unknown-evidence-profile");
        return -1;
    }
    if (status_from_text(fields[2], &evidence->status) != 0) {
        set_error(error, error_capacity, "unknown-evidence-status");
        return -1;
    }

    if (evidence->status == DAK_READINESS_STATUS_VERIFIED) {
        if (copy_field(evidence->command, sizeof(evidence->command), fields[3],
                       error, error_capacity) != 0 ||
            copy_field(evidence->artifact, sizeof(evidence->artifact), fields[4],
                       error, error_capacity) != 0 ||
            copy_field(evidence->target, sizeof(evidence->target), fields[5],
                       error, error_capacity) != 0 ||
            copy_field(evidence->revision, sizeof(evidence->revision), fields[6],
                       error, error_capacity) != 0) {
            set_error(error, error_capacity, "verified-evidence-requires-command-artifact-target-revision");
            return -1;
        }
    } else {
        if (fields[3][0] != '\0' && copy_field(evidence->command, sizeof(evidence->command),
                                                fields[3], error, error_capacity) != 0) {
            return -1;
        }
        if (fields[4][0] != '\0' && copy_field(evidence->artifact, sizeof(evidence->artifact),
                                                fields[4], error, error_capacity) != 0) {
            return -1;
        }
        if (fields[5][0] != '\0' && copy_field(evidence->target, sizeof(evidence->target),
                                                fields[5], error, error_capacity) != 0) {
            return -1;
        }
        if (fields[6][0] != '\0' && copy_field(evidence->revision, sizeof(evidence->revision),
                                                fields[6], error, error_capacity) != 0) {
            return -1;
        }
    }
    return 0;
}

static const dak_readiness_item *find_item(const dak_readiness_item *items,
                                           size_t item_count,
                                           unsigned int id)
{
    size_t index;
    for (index = 0U; index < item_count; ++index) {
        if (items[index].id == id) {
            return &items[index];
        }
    }
    return NULL;
}

int dak_readiness_validate_catalog(const dak_readiness_item *items,
                                   size_t item_count,
                                   size_t expected_count,
                                   char *error,
                                   size_t error_capacity)
{
    size_t index;

    if (items == NULL || item_count == 0U || expected_count == 0U ||
        item_count != expected_count || item_count > DAK_READINESS_MAX_ITEMS) {
        set_error(error, error_capacity, "catalog-count-mismatch");
        return -1;
    }
    for (index = 0U; index < item_count; ++index) {
        if (items[index].id != (unsigned int)(index + 1U)) {
            set_error(error, error_capacity, "catalog-ids-must-be-unique-and-sequential");
            return -1;
        }
        if (items[index].section_id == 0U || items[index].section_id > 13U ||
            (items[index].scope != DAK_READINESS_SCOPE_OS &&
             items[index].scope != DAK_READINESS_SCOPE_APP &&
             items[index].scope != DAK_READINESS_SCOPE_BOTH) ||
            items[index].section_title[0] == '\0' || items[index].description[0] == '\0') {
            set_error(error, error_capacity, "catalog-item-incomplete");
            return -1;
        }
        if (index > 0U && items[index].section_id < items[index - 1U].section_id) {
            set_error(error, error_capacity, "catalog-sections-must-be-ordered");
            return -1;
        }
    }
    return 0;
}

int dak_readiness_validate_evidence(const dak_readiness_item *items,
                                    size_t item_count,
                                    const dak_readiness_evidence *evidence,
                                    size_t evidence_count,
                                    char *error,
                                    size_t error_capacity)
{
    size_t index;
    size_t other;

    if (items == NULL || (evidence_count > 0U && evidence == NULL) ||
        evidence_count > DAK_READINESS_MAX_EVIDENCE) {
        set_error(error, error_capacity, "invalid-evidence-ledger");
        return -1;
    }

    for (index = 0U; index < evidence_count; ++index) {
        const dak_readiness_item *item = find_item(items, item_count, evidence[index].item_id);
        const bool profile_is_applicable = item != NULL &&
            (item->scope == DAK_READINESS_SCOPE_BOTH ||
             (item->scope == DAK_READINESS_SCOPE_OS && evidence[index].profile == DAK_READINESS_PROFILE_OS) ||
             (item->scope == DAK_READINESS_SCOPE_APP && evidence[index].profile == DAK_READINESS_PROFILE_APP));

        if (!profile_is_applicable) {
            set_error(error, error_capacity, "evidence-item-or-profile-not-in-catalog-scope");
            return -1;
        }
        if (evidence[index].status < DAK_READINESS_STATUS_PLANNED ||
            evidence[index].status > DAK_READINESS_STATUS_BLOCKED) {
            set_error(error, error_capacity, "evidence-status-invalid");
            return -1;
        }
        if (evidence[index].status == DAK_READINESS_STATUS_VERIFIED &&
            (evidence[index].command[0] == '\0' || evidence[index].artifact[0] == '\0' ||
             evidence[index].target[0] == '\0' || evidence[index].revision[0] == '\0')) {
            set_error(error, error_capacity, "verified-evidence-is-incomplete");
            return -1;
        }
        for (other = index + 1U; other < evidence_count; ++other) {
            if (evidence[index].item_id == evidence[other].item_id &&
                evidence[index].profile == evidence[other].profile) {
                set_error(error, error_capacity, "duplicate-evidence-record");
                return -1;
            }
        }
    }
    return 0;
}

static dak_readiness_status status_for(const dak_readiness_evidence *evidence,
                                       size_t evidence_count,
                                       unsigned int item_id,
                                       dak_readiness_profile profile)
{
    size_t index;
    for (index = 0U; index < evidence_count; ++index) {
        if (evidence[index].item_id == item_id && evidence[index].profile == profile) {
            return evidence[index].status;
        }
    }
    return DAK_READINESS_STATUS_UNKNOWN;
}

int dak_readiness_evaluate(const dak_readiness_item *items,
                           size_t item_count,
                           const dak_readiness_evidence *evidence,
                           size_t evidence_count,
                           dak_readiness_profile profile,
                           dak_readiness_summary *summary,
                           char *error,
                           size_t error_capacity)
{
    size_t index;

    if (summary == NULL || (profile != DAK_READINESS_PROFILE_OS &&
                            profile != DAK_READINESS_PROFILE_APP)) {
        set_error(error, error_capacity, "invalid-evaluation-profile");
        return -1;
    }
    if (dak_readiness_validate_catalog(items, item_count, item_count,
                                       error, error_capacity) != 0 ||
        dak_readiness_validate_evidence(items, item_count, evidence, evidence_count,
                                        error, error_capacity) != 0) {
        return -1;
    }

    (void)memset(summary, 0, sizeof(*summary));
    for (index = 0U; index < item_count; ++index) {
        dak_readiness_status status;
        const bool applies = items[index].scope == DAK_READINESS_SCOPE_BOTH ||
            (items[index].scope == DAK_READINESS_SCOPE_OS && profile == DAK_READINESS_PROFILE_OS) ||
            (items[index].scope == DAK_READINESS_SCOPE_APP && profile == DAK_READINESS_PROFILE_APP);

        if (!applies) {
            continue;
        }
        ++summary->total;
        status = status_for(evidence, evidence_count, items[index].id, profile);
        switch (status) {
        case DAK_READINESS_STATUS_PLANNED:
            ++summary->planned;
            break;
        case DAK_READINESS_STATUS_PARTIAL:
            ++summary->partial;
            break;
        case DAK_READINESS_STATUS_VERIFIED:
            ++summary->verified;
            break;
        case DAK_READINESS_STATUS_BLOCKED:
            ++summary->blocked;
            break;
        case DAK_READINESS_STATUS_UNKNOWN:
        default:
            ++summary->unknown;
            break;
        }
    }
    summary->candidate_for_review = summary->total > 0U &&
        summary->verified == summary->total && summary->unknown == 0U &&
        summary->planned == 0U && summary->partial == 0U && summary->blocked == 0U;
    return 0;
}

const char *dak_readiness_scope_name(dak_readiness_scope scope)
{
    switch (scope) {
    case DAK_READINESS_SCOPE_OS: return "OS";
    case DAK_READINESS_SCOPE_APP: return "APP";
    case DAK_READINESS_SCOPE_BOTH: return "BOTH";
    default: return "INVALID";
    }
}

const char *dak_readiness_profile_name(dak_readiness_profile profile)
{
    switch (profile) {
    case DAK_READINESS_PROFILE_OS: return "os";
    case DAK_READINESS_PROFILE_APP: return "app";
    default: return "invalid";
    }
}

const char *dak_readiness_status_name(dak_readiness_status status)
{
    switch (status) {
    case DAK_READINESS_STATUS_UNKNOWN: return "unknown";
    case DAK_READINESS_STATUS_PLANNED: return "planned";
    case DAK_READINESS_STATUS_PARTIAL: return "partial";
    case DAK_READINESS_STATUS_VERIFIED: return "verified";
    case DAK_READINESS_STATUS_BLOCKED: return "blocked";
    default: return "invalid";
    }
}
