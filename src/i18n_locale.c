#include "dak/i18n/locale.h"

#include <string.h>

static int ascii_alpha(char value)
{
    return (value >= 'A' && value <= 'Z') || (value >= 'a' && value <= 'z');
}

static int ascii_digit(char value)
{
    return value >= '0' && value <= '9';
}

static int ascii_alnum(char value)
{
    return ascii_alpha(value) || ascii_digit(value);
}

static char ascii_lower(char value)
{
    return (value >= 'A' && value <= 'Z') ? (char)(value + ('a' - 'A')) : value;
}

static char ascii_upper(char value)
{
    return (value >= 'a' && value <= 'z') ? (char)(value - ('a' - 'A')) : value;
}

static int copy_string(char *output, size_t capacity, const char *input)
{
    const size_t length = strlen(input);
    if (capacity == 0U || length >= capacity) return 0;
    (void)memcpy(output, input, length + 1U);
    return 1;
}

int dak_i18n_locale_is_valid(const char *locale_tag)
{
    size_t length;
    size_t starts[DAK_I18N_LOCALE_TAG_MAX / 2U];
    size_t lengths[DAK_I18N_LOCALE_TAG_MAX / 2U];
    size_t segment_count = 0U;
    size_t start = 0U;
    size_t index;
    int private_use = 0;
    int extension = 0;
    unsigned char seen_singletons[36] = {0U};

    if (locale_tag == NULL) return 0;
    length = strlen(locale_tag);
    if (length < 2U || length >= DAK_I18N_LOCALE_TAG_MAX) return 0;

    for (index = 0U; index <= length; ++index) {
        if (locale_tag[index] == '-' || locale_tag[index] == '\\0') {
            const size_t part_length = index - start;
            size_t offset;
            if (part_length == 0U || part_length > 8U ||
                segment_count >= (sizeof(starts) / sizeof(starts[0]))) return 0;
            for (offset = 0U; offset < part_length; ++offset) {
                if (!ascii_alnum(locale_tag[start + offset])) return 0;
            }
            starts[segment_count] = start;
            lengths[segment_count] = part_length;
            ++segment_count;
            start = index + 1U;
        } else if (!ascii_alnum(locale_tag[index])) {
            return 0;
        }
    }

    if (segment_count == 0U) return 0;
    if (lengths[0] == 1U) {
        if (ascii_lower(locale_tag[starts[0]]) != 'x' || segment_count < 2U) return 0;
        private_use = 1;
    } else {
        size_t offset;
        if (lengths[0] < 2U) return 0;
        for (offset = 0U; offset < lengths[0]; ++offset) {
            if (!ascii_alpha(locale_tag[starts[0] + offset])) return 0;
        }
    }

    for (index = 1U; index < segment_count; ++index) {
        if (lengths[index] == 1U && !private_use) {
            const char singleton = ascii_lower(locale_tag[starts[index]]);
            const size_t singleton_index = ascii_digit(singleton)
                ? (size_t)(singleton - '0') + 26U
                : (size_t)(singleton - 'a');
            if (index + 1U >= segment_count || seen_singletons[singleton_index] != 0U) return 0;
            if (singleton != 'x' && lengths[index + 1U] < 2U) return 0;
            seen_singletons[singleton_index] = 1U;
            private_use = singleton == 'x';
            extension = 1;
        } else if (lengths[index] == 1U && private_use) {
            /* Private-use subtags may be one character. */
        } else if (extension && lengths[index] < 2U && !private_use) {
            return 0;
        }
    }
    return 1;
}


dak_i18n_status dak_i18n_locale_normalize(
    const char *input, char *output, size_t output_capacity)
{
    char canonical[DAK_I18N_LOCALE_TAG_MAX];
    size_t input_length;
    size_t index;
    size_t segment_start = 0U;
    size_t segment_index = 0U;
    int extension_mode = 0;

    if (input == NULL || output == NULL || output_capacity == 0U) {
        return DAK_I18N_INVALID_ARGUMENT;
    }
    output[0] = '\0';
    input_length = strlen(input);
    if (input_length >= sizeof(canonical) || !dak_i18n_locale_is_valid(input)) {
        return DAK_I18N_INVALID_TAG;
    }

    for (index = 0U; index <= input_length; ++index) {
        if (input[index] == '-' || input[index] == '\0') {
            const size_t segment_length = index - segment_start;
            size_t offset;
            if (segment_index != 0U) canonical[segment_start - 1U] = '-';
            for (offset = 0U; offset < segment_length; ++offset) {
                char value = input[segment_start + offset];
                const size_t target = segment_start + offset;
                if (segment_index == 0U || extension_mode) {
                    value = ascii_lower(value);
                    if (segment_index == 0U && segment_length == 1U && value == 'x') {
                        extension_mode = 1;
                    }
                } else if (segment_length == 1U) {
                    value = ascii_lower(value);
                    extension_mode = 1;
                } else if (segment_length == 4U && offset == 0U) {
                    value = ascii_upper(value);
                } else if (segment_length == 4U) {
                    value = ascii_lower(value);
                } else if (segment_length == 2U && ascii_alpha(input[segment_start]) &&
                           ascii_alpha(input[segment_start + 1U])) {
                    value = ascii_upper(value);
                } else {
                    value = ascii_lower(value);
                }
                canonical[target] = value;
            }
            ++segment_index;
            segment_start = index + 1U;
        }
    }
    canonical[input_length] = '\0';

    if (strcmp(canonical, "ru-RU") == 0) return copy_string(output, output_capacity, "ru")
        ? DAK_I18N_OK : DAK_I18N_BUFFER_TOO_SMALL;
    if (strcmp(canonical, "uk-UA") == 0) return copy_string(output, output_capacity, "uk")
        ? DAK_I18N_OK : DAK_I18N_BUFFER_TOO_SMALL;
    if (strcmp(canonical, "zh-CN") == 0 || strcmp(canonical, "zh-SG") == 0 ||
        strcmp(canonical, "zh-chs") == 0) {
        return copy_string(output, output_capacity, "zh-Hans")
            ? DAK_I18N_OK : DAK_I18N_BUFFER_TOO_SMALL;
    }

    return copy_string(output, output_capacity, canonical)
        ? DAK_I18N_OK : DAK_I18N_BUFFER_TOO_SMALL;
}

dak_i18n_direction dak_i18n_locale_direction(const char *locale_tag)
{
    char language[9];
    size_t length = 0U;
    const char *separator;

    if (locale_tag == NULL) return DAK_I18N_DIRECTION_LTR;
    separator = strchr(locale_tag, '-');
    length = separator == NULL ? strlen(locale_tag) : (size_t)(separator - locale_tag);
    if (length == 0U || length >= sizeof(language)) return DAK_I18N_DIRECTION_LTR;
    (void)memcpy(language, locale_tag, length);
    language[length] = '\0';
    {
        size_t index;
        for (index = 0U; index < length; ++index) language[index] = ascii_lower(language[index]);
    }

    if (strcmp(language, "ar") == 0 || strcmp(language, "apc") == 0 ||
        strcmp(language, "bal") == 0 || strcmp(language, "bgn") == 0 ||
        strcmp(language, "ckb") == 0 || strcmp(language, "dv") == 0 ||
        strcmp(language, "fa") == 0 || strcmp(language, "he") == 0 ||
        strcmp(language, "ks") == 0 || strcmp(language, "lrc") == 0 ||
        strcmp(language, "mzn") == 0 || strcmp(language, "nqo") == 0 ||
        strcmp(language, "ps") == 0 || strcmp(language, "rhg") == 0 ||
        strcmp(language, "sd") == 0 || strcmp(language, "sdh") == 0 ||
        strcmp(language, "skr") == 0 || strcmp(language, "syr") == 0 ||
        strcmp(language, "ug") == 0 || strcmp(language, "ur") == 0 ||
        strcmp(language, "yi") == 0) {
        return DAK_I18N_DIRECTION_RTL;
    }
    return DAK_I18N_DIRECTION_LTR;
}

static int append_unique(
    char output[][DAK_I18N_LOCALE_TAG_MAX], size_t *count,
    size_t capacity, const char *tag)
{
    size_t index;
    for (index = 0U; index < *count; ++index) {
        if (strcmp(output[index], tag) == 0) return 1;
    }
    if (*count >= capacity) return 0;
    if (!copy_string(output[*count], DAK_I18N_LOCALE_TAG_MAX, tag)) return 0;
    ++(*count);
    return 1;
}

dak_i18n_status dak_i18n_locale_fallback_chain(
    const char *requested_tag,
    const char *source_tag,
    char output[][DAK_I18N_LOCALE_TAG_MAX],
    size_t output_capacity,
    size_t *output_count)
{
    char requested[DAK_I18N_LOCALE_TAG_MAX];
    char source[DAK_I18N_LOCALE_TAG_MAX];
    char candidate[DAK_I18N_LOCALE_TAG_MAX];
    size_t count = 0U;
    size_t length;

    if (output_count != NULL) *output_count = 0U;
    if (requested_tag == NULL || source_tag == NULL || output == NULL ||
        output_count == NULL || output_capacity == 0U) return DAK_I18N_INVALID_ARGUMENT;
    if (dak_i18n_locale_normalize(requested_tag, requested, sizeof(requested)) != DAK_I18N_OK ||
        dak_i18n_locale_normalize(source_tag, source, sizeof(source)) != DAK_I18N_OK) {
        return DAK_I18N_INVALID_TAG;
    }
    if (!copy_string(candidate, sizeof(candidate), requested)) return DAK_I18N_BUFFER_TOO_SMALL;

    for (;;) {
        if (!append_unique(output, &count, output_capacity, candidate)) return DAK_I18N_BUFFER_TOO_SMALL;
        length = strlen(candidate);
        if (length >= 2U && candidate[0] == 'x' && candidate[1] == '-') break;
        {
            size_t cursor;
            size_t extension_start = length;
            for (cursor = 0U; cursor < length; ++cursor) {
                if (candidate[cursor] == '-' && cursor + 2U < length &&
                    candidate[cursor + 2U] == '-') {
                    extension_start = cursor;
                    break;
                }
                if (candidate[cursor] == '-' && cursor + 2U == length) {
                    extension_start = cursor;
                    break;
                }
            }
            if (extension_start < length) {
                if (extension_start == 1U && candidate[0] == 'x') break;
                candidate[extension_start] = '\0';
                continue;
            }
        }
        while (length > 0U && candidate[length - 1U] != '-') --length;
        if (length == 0U) break;
        candidate[length - 1U] = '\0';
    }
    if (!append_unique(output, &count, output_capacity, source)) return DAK_I18N_BUFFER_TOO_SMALL;
    *output_count = count;
    return DAK_I18N_OK;
}

dak_i18n_status dak_i18n_translate(
    const char *requested_tag,
    const char *source_tag,
    const char *message_id,
    dak_i18n_lookup_fn lookup,
    void *lookup_context,
    char *output,
    size_t output_capacity,
    char *resolved_locale,
    size_t resolved_locale_capacity)
{
    char chain[DAK_I18N_LOCALE_CHAIN_MAX][DAK_I18N_LOCALE_TAG_MAX];
    size_t chain_count = 0U;
    size_t index;

    if (output != NULL && output_capacity > 0U) output[0] = '\0';
    if (resolved_locale != NULL && resolved_locale_capacity > 0U) resolved_locale[0] = '\0';
    if (requested_tag == NULL || source_tag == NULL || message_id == NULL ||
        message_id[0] == '\0' || lookup == NULL || output == NULL ||
        output_capacity == 0U) return DAK_I18N_INVALID_ARGUMENT;

    {
        const dak_i18n_status chain_status = dak_i18n_locale_fallback_chain(
            requested_tag, source_tag, chain, DAK_I18N_LOCALE_CHAIN_MAX, &chain_count);
        if (chain_status != DAK_I18N_OK) return chain_status;
    }

    for (index = 0U; index < chain_count; ++index) {
        const char *translation = lookup(lookup_context, chain[index], message_id);
        if (translation == NULL || translation[0] == '\0') continue;
        if (!copy_string(output, output_capacity, translation)) return DAK_I18N_BUFFER_TOO_SMALL;
        if (resolved_locale != NULL && resolved_locale_capacity > 0U &&
            !copy_string(resolved_locale, resolved_locale_capacity, chain[index])) {
            output[0] = '\0';
            return DAK_I18N_BUFFER_TOO_SMALL;
        }
        return DAK_I18N_OK;
    }
    return DAK_I18N_NOT_FOUND;
}
