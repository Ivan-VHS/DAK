#include "dak/kavun/vision_search.h"

#include <string.h>

static bool bounded_text(const char *value, size_t limit)
{
    size_t length;

    if (value == NULL) {
        return false;
    }

    length = strlen(value);
    if (length == 0U || length > limit) {
        return false;
    }

    for (size_t index = 0U; index < length; ++index) {
        const unsigned char character = (unsigned char)value[index];
        if (character < 0x20U || character == 0x7fU) {
            return false;
        }
    }

    return true;
}

static bool https_url_valid(const char *value)
{
    const char *host;
    const char *host_end;
    size_t length;

    if (!bounded_text(value, DAK_KAVUN_SEARCH_MAX_URL)) {
        return false;
    }

    if (strncmp(value, "https://", 8U) != 0) {
        return false;
    }

    host = value + 8U;
    host_end = strpbrk(host, "/?#");
    if (host_end == NULL) {
        host_end = value + strlen(value);
    }
    if (host_end == host) {
        return false;
    }

    for (const unsigned char *cursor = (const unsigned char *)value; *cursor != '\0'; ++cursor) {
        if ((unsigned char)*cursor <= 0x20U || (unsigned char)*cursor == 0x7fU || (unsigned char)*cursor == 0x5cU) {
            return false;
        }
    }

    for (const char *cursor = host; cursor < host_end; ++cursor) {
        if (*cursor == '@') {
            return false;
        }
    }

    length = (size_t)(host_end - host);
    if (length == 0U || length > 253U || host[0] == '.' || host[0] == '-') {
        return false;
    }
    return host[length - 1U] != '.' && host[length - 1U] != '-';
}

static bool provider_id_valid(const char *value)
{
    size_t length;

    if (!bounded_text(value, DAK_KAVUN_SEARCH_MAX_PROVIDER_ID)) {
        return false;
    }

    length = strlen(value);
    for (size_t index = 0U; index < length; ++index) {
        const unsigned char character = (unsigned char)value[index];
        const bool ascii_letter =
            (character >= 'a' && character <= 'z')
            || (character >= 'A' && character <= 'Z');
        const bool digit = character >= '0' && character <= '9';

        if (!ascii_letter && !digit && character != '-' && character != '_' && character != '.') {
            return false;
        }
    }

    return true;
}

bool dak_kavun_search_build_plan(
    const dak_kavun_search_preferences *preferences,
    dak_kavun_search_plan *plan)
{
    if (preferences == NULL || plan == NULL) {
        return false;
    }

    plan->mode = DAK_KAVUN_SEARCH_DISABLED;
    plan->upload_derived_preview = false;
    plan->upload_original_photo = false;

    if (!preferences->automatic_on_open || !preferences->network_allowed) {
        return true;
    }

    if (preferences->derived_preview_upload_allowed && preferences->sanitized_preview_available) {
        plan->mode = DAK_KAVUN_SEARCH_REVERSE_IMAGE;
        plan->upload_derived_preview = true;
        return true;
    }

    if (preferences->local_description_available) {
        plan->mode = DAK_KAVUN_SEARCH_TEXT_QUERY;
    }

    return true;
}

bool dak_kavun_search_candidate_valid(
    const dak_kavun_search_candidate *candidate)
{
    if (candidate == NULL) {
        return false;
    }

    if (!provider_id_valid(candidate->provider_id)
        || !bounded_text(candidate->title, DAK_KAVUN_SEARCH_MAX_TITLE)
        || !https_url_valid(candidate->image_url)
        || !https_url_valid(candidate->source_url)) {
        return false;
    }

    return candidate->similarity_permille <= DAK_KAVUN_SEARCH_MAX_SIMILARITY;
}

bool dak_kavun_search_sort_candidates(
    dak_kavun_search_candidate *candidates,
    size_t count)
{
    if (count > DAK_KAVUN_SEARCH_MAX_CANDIDATES) {
        return false;
    }
    if (count != 0U && candidates == NULL) {
        return false;
    }

    for (size_t index = 0U; index < count; ++index) {
        if (!dak_kavun_search_candidate_valid(&candidates[index])) {
            return false;
        }
    }

    for (size_t index = 1U; index < count; ++index) {
        dak_kavun_search_candidate current = candidates[index];
        size_t destination = index;

        while (destination > 0U
            && candidates[destination - 1U].similarity_permille < current.similarity_permille) {
            candidates[destination] = candidates[destination - 1U];
            --destination;
        }

        candidates[destination] = current;
    }

    return true;
}
