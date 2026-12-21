#include "dak/kavun/photo_search.h"

#include <stdio.h>
#include <string.h>

typedef struct DakJsonSlice {
    const char *begin;
    const char *end;
} DakJsonSlice;

static void json_skip_space(const char **cursor, const char *end)
{
    while (*cursor < end) {
        const char value = **cursor;
        if (value != ' ' && value != '\t' && value != '\r' && value != '\n') {
            break;
        }
        ++(*cursor);
    }
}

static int json_hex_value(char value)
{
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    return -1;
}

static int json_read_u16(const char **cursor, const char *end, uint32_t *value_out)
{
    uint32_t value = 0U;
    unsigned index;

    if (cursor == NULL || value_out == NULL || (size_t)(end - *cursor) < 4U) {
        return 0;
    }
    for (index = 0U; index < 4U; ++index) {
        const int digit = json_hex_value((*cursor)[index]);
        if (digit < 0) return 0;
        value = (value << 4U) | (uint32_t)digit;
    }
    *cursor += 4;
    *value_out = value;
    return 1;
}

static int json_append_utf8(
    char *output,
    size_t capacity,
    size_t *length,
    uint32_t codepoint
)
{
    uint8_t bytes[4];
    size_t count;

    if (codepoint <= UINT32_C(0x7f)) {
        bytes[0] = (uint8_t)codepoint;
        count = 1U;
    } else if (codepoint <= UINT32_C(0x7ff)) {
        bytes[0] = (uint8_t)(UINT32_C(0xc0) | (codepoint >> 6U));
        bytes[1] = (uint8_t)(UINT32_C(0x80) | (codepoint & UINT32_C(0x3f)));
        count = 2U;
    } else if (codepoint <= UINT32_C(0xffff)) {
        if (codepoint >= UINT32_C(0xd800) && codepoint <= UINT32_C(0xdfff)) {
            return 0;
        }
        bytes[0] = (uint8_t)(UINT32_C(0xe0) | (codepoint >> 12U));
        bytes[1] = (uint8_t)(UINT32_C(0x80) | ((codepoint >> 6U) & UINT32_C(0x3f)));
        bytes[2] = (uint8_t)(UINT32_C(0x80) | (codepoint & UINT32_C(0x3f)));
        count = 3U;
    } else if (codepoint <= UINT32_C(0x10ffff)) {
        bytes[0] = (uint8_t)(UINT32_C(0xf0) | (codepoint >> 18U));
        bytes[1] = (uint8_t)(UINT32_C(0x80) | ((codepoint >> 12U) & UINT32_C(0x3f)));
        bytes[2] = (uint8_t)(UINT32_C(0x80) | ((codepoint >> 6U) & UINT32_C(0x3f)));
        bytes[3] = (uint8_t)(UINT32_C(0x80) | (codepoint & UINT32_C(0x3f)));
        count = 4U;
    } else {
        return 0;
    }

    if (*length > capacity || count >= capacity - *length) return 0;
    memcpy(output + *length, bytes, count);
    *length += count;
    return 1;
}

static int json_skip_string(const char **cursor, const char *end)
{
    const char *position = *cursor;

    if (position >= end || *position != '"') return 0;
    ++position;

    while (position < end) {
        const unsigned char value = (unsigned char)*position++;
        if (value == (unsigned char)'"') {
            *cursor = position;
            return 1;
        }
        if (value < 0x20U) return 0;
        if (value == (unsigned char)'\\') {
            uint32_t codepoint;
            if (position >= end) return 0;
            switch (*position++) {
                case '"':
                case '\\':
                case '/':
                case 'b':
                case 'f':
                case 'n':
                case 'r':
                case 't':
                    break;
                case 'u':
                    if (!json_read_u16(&position, end, &codepoint)) return 0;
                    if (codepoint >= UINT32_C(0xd800) && codepoint <= UINT32_C(0xdbff)) {
                        uint32_t low;
                        if ((size_t)(end - position) < 6U
                            || position[0] != '\\' || position[1] != 'u') {
                            return 0;
                        }
                        position += 2;
                        if (!json_read_u16(&position, end, &low)
                            || low < UINT32_C(0xdc00) || low > UINT32_C(0xdfff)) {
                            return 0;
                        }
                    } else if (codepoint >= UINT32_C(0xdc00)
                               && codepoint <= UINT32_C(0xdfff)) {
                        return 0;
                    }
                    break;
                default:
                    return 0;
            }
        }
    }
    return 0;
}

static int json_read_string(
    const char **cursor,
    const char *end,
    char *output,
    size_t output_capacity
)
{
    const char *position = *cursor;
    size_t length = 0U;

    if (output == NULL || output_capacity == 0U
        || position >= end || *position != '"') {
        return 0;
    }
    ++position;

    while (position < end) {
        uint32_t codepoint;
        const unsigned char value = (unsigned char)*position++;

        if (value == (unsigned char)'"') {
            output[length] = '\0';
            *cursor = position;
            return 1;
        }
        if (value < 0x20U) return 0;

        if (value == (unsigned char)'\\') {
            if (position >= end) return 0;
            switch (*position++) {
                case '"': codepoint = (uint32_t)'"'; break;
                case '\\': codepoint = (uint32_t)'\\'; break;
                case '/': codepoint = (uint32_t)'/'; break;
                case 'b': codepoint = UINT32_C(0x08); break;
                case 'f': codepoint = UINT32_C(0x0c); break;
                case 'n': codepoint = UINT32_C(0x0a); break;
                case 'r': codepoint = UINT32_C(0x0d); break;
                case 't': codepoint = UINT32_C(0x09); break;
                case 'u': {
                    if (!json_read_u16(&position, end, &codepoint)) return 0;
                    if (codepoint >= UINT32_C(0xd800) && codepoint <= UINT32_C(0xdbff)) {
                        uint32_t low;
                        if ((size_t)(end - position) < 6U
                            || position[0] != '\\' || position[1] != 'u') {
                            return 0;
                        }
                        position += 2;
                        if (!json_read_u16(&position, end, &low)
                            || low < UINT32_C(0xdc00) || low > UINT32_C(0xdfff)) {
                            return 0;
                        }
                        codepoint = UINT32_C(0x10000)
                            + ((codepoint - UINT32_C(0xd800)) << 10U)
                            + (low - UINT32_C(0xdc00));
                    } else if (codepoint >= UINT32_C(0xdc00)
                               && codepoint <= UINT32_C(0xdfff)) {
                        return 0;
                    }
                    break;
                }
                default:
                    return 0;
            }
            if (!json_append_utf8(output, output_capacity, &length, codepoint)) return 0;
        } else {
            if (length + 1U >= output_capacity) return 0;
            output[length++] = (char)value;
        }
    }
    return 0;
}

static int json_skip_value(const char **cursor, const char *end, unsigned depth)
{
    const char *position = *cursor;

    if (depth > 32U) return 0;
    json_skip_space(&position, end);
    if (position >= end) return 0;

    if (*position == '"') {
        if (!json_skip_string(&position, end)) return 0;
    } else if (*position == '{') {
        ++position;
        json_skip_space(&position, end);
        if (position < end && *position == '}') {
            ++position;
        } else {
            for (;;) {
                if (!json_skip_string(&position, end)) return 0;
                json_skip_space(&position, end);
                if (position >= end || *position != ':') return 0;
                ++position;
                if (!json_skip_value(&position, end, depth + 1U)) return 0;
                json_skip_space(&position, end);
                if (position >= end) return 0;
                if (*position == '}') {
                    ++position;
                    break;
                }
                if (*position != ',') return 0;
                ++position;
                json_skip_space(&position, end);
            }
        }
    } else if (*position == '[') {
        ++position;
        json_skip_space(&position, end);
        if (position < end && *position == ']') {
            ++position;
        } else {
            for (;;) {
                if (!json_skip_value(&position, end, depth + 1U)) return 0;
                json_skip_space(&position, end);
                if (position >= end) return 0;
                if (*position == ']') {
                    ++position;
                    break;
                }
                if (*position != ',') return 0;
                ++position;
                json_skip_space(&position, end);
            }
        }
    } else {
        const char *start = position;
        while (position < end && *position != ',' && *position != ']'
               && *position != '}' && *position != ' '
               && *position != '\t' && *position != '\r'
               && *position != '\n') {
            ++position;
        }
        if (position == start) return 0;
    }

    *cursor = position;
    return 1;
}

static int json_object_member(
    DakJsonSlice object,
    const char *name,
    DakJsonSlice *value_out,
    int *found_out
)
{
    const char *position = object.begin;
    const char *end = object.end;
    int found = 0;
    DakJsonSlice found_value = {NULL, NULL};

    if (name == NULL || value_out == NULL || found_out == NULL) return 0;
    json_skip_space(&position, end);
    if (position >= end || *position != '{') return 0;
    ++position;
    json_skip_space(&position, end);

    if (position < end && *position == '}') {
        ++position;
    } else {
        for (;;) {
            char key[128];
            const char *value_begin;

            if (!json_read_string(&position, end, key, sizeof(key))) return 0;
            json_skip_space(&position, end);
            if (position >= end || *position != ':') return 0;
            ++position;
            json_skip_space(&position, end);
            value_begin = position;
            if (!json_skip_value(&position, end, 1U)) return 0;

            if (!found && strcmp(key, name) == 0) {
                found_value.begin = value_begin;
                found_value.end = position;
                found = 1;
            }

            json_skip_space(&position, end);
            if (position >= end) return 0;
            if (*position == '}') {
                ++position;
                break;
            }
            if (*position != ',') return 0;
            ++position;
            json_skip_space(&position, end);
        }
    }

    json_skip_space(&position, end);
    if (position != end) return 0;
    *value_out = found_value;
    *found_out = found;
    return 1;
}

static int json_array_first(DakJsonSlice array, DakJsonSlice *item_out, int *has_item_out)
{
    const char *position = array.begin;
    const char *end = array.end;

    if (item_out == NULL || has_item_out == NULL) return 0;
    json_skip_space(&position, end);
    if (position >= end || *position != '[') return 0;
    ++position;
    json_skip_space(&position, end);

    if (position < end && *position == ']') {
        ++position;
        json_skip_space(&position, end);
        if (position != end) return 0;
        *has_item_out = 0;
        item_out->begin = NULL;
        item_out->end = NULL;
        return 1;
    }

    item_out->begin = position;
    if (!json_skip_value(&position, end, 1U)) return 0;
    item_out->end = position;
    json_skip_space(&position, end);

    while (position < end && *position == ',') {
        ++position;
        json_skip_space(&position, end);
        if (!json_skip_value(&position, end, 1U)) return 0;
        json_skip_space(&position, end);
    }
    if (position >= end || *position != ']') return 0;
    ++position;
    json_skip_space(&position, end);
    if (position != end) return 0;

    *has_item_out = 1;
    return 1;
}

static int url_is_safe_https(const char *url)
{
    const char *authority;
    const char *authority_end;
    const char *host_end;
    size_t host_length;
    size_t authority_length;
    size_t index;

    if (url == NULL || strncmp(url, "https://", 8U) != 0) return 0;
    authority = url + 8;
    authority_end = authority;
    while (*authority_end != '\0' && *authority_end != '/'
           && *authority_end != '?' && *authority_end != '#') {
        ++authority_end;
    }
    authority_length = (size_t)(authority_end - authority);
    host_end = authority;
    while (host_end < authority_end && *host_end != ':') ++host_end;
    host_length = (size_t)(host_end - authority);

    if (host_length == 0U || host_length >= 256U) return 0;
    if (memchr(authority, '@', authority_length) != NULL
        || memchr(authority, '\\', authority_length) != NULL
        || authority[0] == '[') {
        return 0;
    }
    if (host_length < 3U || memchr(authority, '.', host_length) == NULL) return 0;

    if (host_end < authority_end) {
        const char *port = host_end + 1;
        unsigned port_value = 0U;
        size_t port_digits = (size_t)(authority_end - port);
        if (port_digits == 0U || port_digits > 5U) return 0;
        for (index = 0U; index < port_digits; ++index) {
            if (port[index] < '0' || port[index] > '9') return 0;
            port_value = port_value * 10U + (unsigned)(port[index] - '0');
        }
        if (port_value == 0U || port_value > 65535U) return 0;
    }

    for (index = 0U; url[index] != '\0'; ++index) {
        const unsigned char value = (unsigned char)url[index];
        if (value <= 0x20U || value >= 0x7fU || value == (unsigned char)'\\') {
            return 0;
        }
    }

    if ((host_length == 9U && strncmp(authority, "localhost", 9U) == 0)
        || (host_length > 10U
            && strncmp(authority + host_length - 10U, ".localhost", 10U) == 0)
        || (host_length > 6U
            && strncmp(authority + host_length - 6U, ".local", 6U) == 0)
        || strncmp(authority, "127.", 4U) == 0
        || strncmp(authority, "10.", 3U) == 0
        || strncmp(authority, "192.168.", 8U) == 0
        || strncmp(authority, "169.254.", 8U) == 0
        || strncmp(authority, "0.", 2U) == 0) {
        return 0;
    }

    if (strncmp(authority, "172.", 4U) == 0 && host_length > 4U) {
        const char *octet = authority + 4;
        unsigned value = 0U;
        while (octet < authority + host_length && *octet >= '0' && *octet <= '9') {
            value = value * 10U + (unsigned)(*octet - '0');
            ++octet;
        }
        if (octet < authority + host_length && *octet == '.'
            && value >= 16U && value <= 31U) {
            return 0;
        }
    }

    return 1;
}

static int response_add_url(
    DakKavunPhotoSearchResponse *response,
    const char *url,
    DakKavunPhotoMatchKind match_kind
)
{
    uint32_t index;
    DakKavunPhotoSearchResult *result;

    if (!url_is_safe_https(url)) return 1;
    for (index = 0U; index < response->result_count; ++index) {
        if (strcmp(response->results[index].image_url, url) == 0) return 1;
    }
    if (response->result_count >= DAK_KAVUN_PHOTO_SEARCH_MAX_RESULTS) return 1;

    result = &response->results[response->result_count];
    result->struct_size = (uint32_t)sizeof(*result);
    result->match_kind = (uint32_t)match_kind;
    memcpy(result->image_url, url, strlen(url) + 1U);
    ++response->result_count;
    return 1;
}

static int json_collect_image_array(
    DakJsonSlice array,
    DakKavunPhotoMatchKind match_kind,
    DakKavunPhotoSearchResponse *response
)
{
    const char *position = array.begin;
    const char *end = array.end;

    json_skip_space(&position, end);
    if (position >= end || *position != '[') return 0;
    ++position;
    json_skip_space(&position, end);

    if (position < end && *position == ']') {
        ++position;
        json_skip_space(&position, end);
        return position == end;
    }

    for (;;) {
        DakJsonSlice item;
        DakJsonSlice url_value;
        int has_url = 0;

        item.begin = position;
        if (!json_skip_value(&position, end, 1U)) return 0;
        item.end = position;

        if (*item.begin == '{') {
            if (!json_object_member(item, "url", &url_value, &has_url)) return 0;
            if (has_url) {
                char url[DAK_KAVUN_PHOTO_SEARCH_MAX_URL_BYTES];
                const char *url_position = url_value.begin;
                if (!json_read_string(&url_position, url_value.end,
                                      url, sizeof(url))
                    || url_position != url_value.end) {
                    return 0;
                }
                (void)response_add_url(response, url, match_kind);
            }
        }

        json_skip_space(&position, end);
        if (position >= end) return 0;
        if (*position == ']') {
            ++position;
            break;
        }
        if (*position != ',') return 0;
        ++position;
        json_skip_space(&position, end);
    }

    json_skip_space(&position, end);
    return position == end;
}

static int json_read_first_label(
    DakJsonSlice array,
    char *label_out,
    size_t label_capacity
)
{
    DakJsonSlice first;
    DakJsonSlice label_value;
    int has_item = 0;
    int has_label = 0;
    const char *position;

    if (!json_array_first(array, &first, &has_item)) return 0;
    if (!has_item) return 1;
    if (*first.begin != '{') return 1;
    if (!json_object_member(first, "label", &label_value, &has_label)) return 0;
    if (!has_label) return 1;

    position = label_value.begin;
    return json_read_string(&position, label_value.end, label_out, label_capacity)
        && position == label_value.end;
}

DakKavunPhotoSearchStatus dak_kavun_photo_search_build_request(
    const DakKavunPhotoSearchInput *input,
    char *output,
    size_t output_capacity,
    size_t *required_capacity_out
)
{
    static const char prefix[] = "{\"requests\":[{\"image\":{\"content\":\"";
    char suffix[96];
    size_t base64_size;
    size_t prefix_size = sizeof(prefix) - 1U;
    size_t suffix_size;
    size_t required;
    size_t position;
    int suffix_written;

    if (required_capacity_out != NULL) *required_capacity_out = 0U;
    if (output != NULL && output_capacity > 0U) output[0] = '\0';

    if (input == NULL) return DAK_KAVUN_PHOTO_SEARCH_INVALID_ARGUMENT;
    if (input->struct_size < (uint32_t)sizeof(*input)
        || input->abi_major != DAK_KAVUN_PHOTO_SEARCH_ABI_MAJOR
        || input->abi_minor > DAK_KAVUN_PHOTO_SEARCH_ABI_MINOR) {
        return DAK_KAVUN_PHOTO_SEARCH_ABI_MISMATCH;
    }
    if (input->consent_granted != 1U) {
        return DAK_KAVUN_PHOTO_SEARCH_CONSENT_REQUIRED;
    }
    if (input->image_bytes == NULL || input->image_size == 0U
        || input->max_results == 0U
        || input->max_results > DAK_KAVUN_PHOTO_SEARCH_MAX_RESULTS
        || (input->image_format != DAK_KAVUN_PHOTO_FORMAT_JPEG
            && input->image_format != DAK_KAVUN_PHOTO_FORMAT_PNG)) {
        return DAK_KAVUN_PHOTO_SEARCH_INVALID_ARGUMENT;
    }
    if (input->image_size > DAK_KAVUN_PHOTO_SEARCH_MAX_IMAGE_BYTES) {
        return DAK_KAVUN_PHOTO_SEARCH_IMAGE_TOO_LARGE;
    }
    if (input->image_size > (SIZE_MAX - 2U) / 4U * 3U) {
        return DAK_KAVUN_PHOTO_SEARCH_INVALID_ARGUMENT;
    }

    base64_size = ((input->image_size + 2U) / 3U) * 4U;
    suffix_written = snprintf(
        suffix, sizeof(suffix),
        "\"},\"features\":[{\"type\":\"WEB_DETECTION\",\"maxResults\":%u}]}]}",
        input->max_results
    );
    if (suffix_written < 0 || (size_t)suffix_written >= sizeof(suffix)) {
        return DAK_KAVUN_PHOTO_SEARCH_INVALID_ARGUMENT;
    }
    suffix_size = (size_t)suffix_written;

    if (prefix_size > SIZE_MAX - base64_size
        || prefix_size + base64_size > SIZE_MAX - suffix_size - 1U) {
        return DAK_KAVUN_PHOTO_SEARCH_INVALID_ARGUMENT;
    }
    required = prefix_size + base64_size + suffix_size + 1U;
    if (required_capacity_out != NULL) *required_capacity_out = required;
    if (output == NULL || output_capacity < required) {
        return DAK_KAVUN_PHOTO_SEARCH_BUFFER_TOO_SMALL;
    }

    memcpy(output, prefix, prefix_size);
    position = prefix_size;

    {
        static const char alphabet[] =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        size_t input_index = 0U;
        while (input_index < input->image_size) {
            const size_t remaining = input->image_size - input_index;
            const uint32_t a = (uint32_t)input->image_bytes[input_index++];
            const uint32_t b = remaining > 1U ? (uint32_t)input->image_bytes[input_index++] : 0U;
            const uint32_t c = remaining > 2U ? (uint32_t)input->image_bytes[input_index++] : 0U;

            output[position++] = alphabet[(a >> 2U) & 0x3fU];
            output[position++] = alphabet[((a & 0x03U) << 4U) | (b >> 4U)];
            output[position++] = remaining > 1U
                ? alphabet[((b & 0x0fU) << 2U) | (c >> 6U)] : '=';
            output[position++] = remaining > 2U ? alphabet[c & 0x3fU] : '=';
        }
    }

    memcpy(output + position, suffix, suffix_size);
    position += suffix_size;
    output[position] = '\0';
    return DAK_KAVUN_PHOTO_SEARCH_OK;
}

DakKavunPhotoSearchStatus dak_kavun_photo_search_parse_response(
    const char *response_json,
    size_t response_size,
    DakKavunPhotoSearchResponse *response_out
)
{
    DakJsonSlice root;
    DakJsonSlice responses;
    DakJsonSlice first_response;
    DakJsonSlice web_detection;
    DakJsonSlice array;
    const char *position;
    int found = 0;
    int has_first = 0;

    if (response_out == NULL) return DAK_KAVUN_PHOTO_SEARCH_INVALID_ARGUMENT;

    memset(response_out, 0, sizeof(*response_out));
    response_out->struct_size = (uint32_t)sizeof(*response_out);
    if (response_json == NULL || response_size == 0U) {
        return DAK_KAVUN_PHOTO_SEARCH_INVALID_ARGUMENT;
    }
    if (response_size > DAK_KAVUN_PHOTO_SEARCH_MAX_RESPONSE_BYTES) {
        return DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE;
    }

    root.begin = response_json;
    root.end = response_json + response_size;
    position = root.begin;
    if (!json_skip_value(&position, root.end, 0U)) {
        return DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE;
    }
    json_skip_space(&position, root.end);
    if (position != root.end) return DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE;

    if (!json_object_member(root, "responses", &responses, &found)) {
        return DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE;
    }
    if (!found) return DAK_KAVUN_PHOTO_SEARCH_NO_RESULTS;
    if (!json_array_first(responses, &first_response, &has_first)) {
        return DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE;
    }
    if (!has_first || *first_response.begin != '{') {
        return DAK_KAVUN_PHOTO_SEARCH_NO_RESULTS;
    }

    if (!json_object_member(first_response, "webDetection",
                            &web_detection, &found)) {
        return DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE;
    }
    if (!found || *web_detection.begin != '{') {
        return DAK_KAVUN_PHOTO_SEARCH_NO_RESULTS;
    }

    if (!json_object_member(web_detection, "bestGuessLabels", &array, &found)) {
        return DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE;
    }
    if (found && !json_read_first_label(
            array,
            response_out->best_guess_label,
            sizeof(response_out->best_guess_label))) {
        return DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE;
    }

    if (!json_object_member(web_detection, "visuallySimilarImages",
                            &array, &found)) {
        return DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE;
    }
    if (found && !json_collect_image_array(
            array, DAK_KAVUN_PHOTO_MATCH_VISUALLY_SIMILAR, response_out)) {
        return DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE;
    }

    if (!json_object_member(web_detection, "partialMatchingImages",
                            &array, &found)) {
        return DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE;
    }
    if (found && !json_collect_image_array(
            array, DAK_KAVUN_PHOTO_MATCH_PARTIAL, response_out)) {
        return DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE;
    }

    if (!json_object_member(web_detection, "fullMatchingImages",
                            &array, &found)) {
        return DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE;
    }
    if (found && !json_collect_image_array(
            array, DAK_KAVUN_PHOTO_MATCH_EXACT, response_out)) {
        return DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE;
    }

    return response_out->result_count > 0U
        ? DAK_KAVUN_PHOTO_SEARCH_OK
        : DAK_KAVUN_PHOTO_SEARCH_NO_RESULTS;
}

const char *dak_kavun_photo_search_status_name(
    DakKavunPhotoSearchStatus status
)
{
    switch (status) {
        case DAK_KAVUN_PHOTO_SEARCH_OK:
            return "ok";
        case DAK_KAVUN_PHOTO_SEARCH_INVALID_ARGUMENT:
            return "invalid argument";
        case DAK_KAVUN_PHOTO_SEARCH_ABI_MISMATCH:
            return "ABI mismatch";
        case DAK_KAVUN_PHOTO_SEARCH_CONSENT_REQUIRED:
            return "explicit photo-search consent is required";
        case DAK_KAVUN_PHOTO_SEARCH_IMAGE_TOO_LARGE:
            return "prepared image exceeds the 4 MiB limit";
        case DAK_KAVUN_PHOTO_SEARCH_BUFFER_TOO_SMALL:
            return "request buffer is too small";
        case DAK_KAVUN_PHOTO_SEARCH_MALFORMED_RESPONSE:
            return "malformed web-detection response";
        case DAK_KAVUN_PHOTO_SEARCH_NO_RESULTS:
            return "no visual matches found";
        default:
            return "unknown photo-search status";
    }
}
