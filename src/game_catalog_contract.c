#include "dak/game/catalog_contract.h"

#include <stddef.h>

static size_t bounded_length(const char *value, size_t maximum)
{
    size_t length = 0u;

    if (value == NULL) {
        return maximum + 1u;
    }

    while (length <= maximum && value[length] != '\0') {
        ++length;
    }

    return length;
}

static int valid_game_id(const char *value)
{
    const size_t length = bounded_length(value, 64u);
    size_t index;

    if (length == 0u || length > 64u || value[0] == '-' || value[length - 1u] == '-') {
        return 0;
    }

    for (index = 0u; index < length; ++index) {
        const char character = value[index];
        const int lowercase = character >= 'a' && character <= 'z';
        const int digit = character >= '0' && character <= '9';

        if (!lowercase && !digit && character != '-') {
            return 0;
        }
        if (character == '-' && index > 0u && value[index - 1u] == '-') {
            return 0;
        }
    }

    return 1;
}

static int valid_status(const char *value)
{
    const size_t length = bounded_length(value, 32u);

    if (length > 32u) {
        return 0;
    }

    if (length == sizeof("in_review") - 1u) {
        const char expected[] = "in_review";
        size_t index;
        for (index = 0u; index < length; ++index) {
            if (value[index] != expected[index]) return 0;
        }
        return 1;
    }

    if (length == sizeof("external_pending") - 1u) {
        const char expected[] = "external_pending";
        size_t index;
        for (index = 0u; index < length; ++index) {
            if (value[index] != expected[index]) return 0;
        }
        return 1;
    }

    if (length == sizeof("planned") - 1u) {
        const char expected[] = "planned";
        size_t index;
        for (index = 0u; index < length; ++index) {
            if (value[index] != expected[index]) return 0;
        }
        return 1;
    }

    return 0;
}

int dak_game_catalog_entry_contract_valid(
    const char *game_id,
    const char *status,
    int launchable)
{
    if (launchable != 0) {
        return 0;
    }

    return valid_game_id(game_id) && valid_status(status);
}
