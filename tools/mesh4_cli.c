#include "dak/federation/mesh4.h"

#include <ctype.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>

#define INPUT_TOKEN_CAPACITY 64u
#define MATRIX_CAPACITY (DAK_MESH4_MAX_NODES * DAK_MESH4_MAX_NODES)

static int read_token(FILE *input, char *buffer, size_t capacity) {
    int character;
    size_t length = 0u;

    do {
        character = fgetc(input);
    } while (character != EOF && isspace((unsigned char)character) != 0);

    if (character == EOF) {
        return 0;
    }

    do {
        if (length + 1u >= capacity) {
            return -1;
        }
        buffer[length++] = (char)character;
        character = fgetc(input);
    } while (character != EOF && isspace((unsigned char)character) == 0);

    buffer[length] = '\0';
    return 1;
}

static int parse_unsigned(const char *token, uint64_t *value) {
    uint64_t parsed = 0u;

    if (token == NULL || value == NULL || token[0] == '\0') {
        return 0;
    }

    for (const unsigned char *cursor = (const unsigned char *)token;
         *cursor != '\0'; ++cursor) {
        if (*cursor < (unsigned char)'0' || *cursor > (unsigned char)'9') {
            return 0;
        }

        const uint64_t digit = (uint64_t)(*cursor - (unsigned char)'0');
        if (parsed > (UINT64_MAX - digit) / 10u) {
            return 0;
        }
        parsed = parsed * 10u + digit;
    }

    *value = parsed;
    return 1;
}

int main(void) {
    uint64_t adjacency[MATRIX_CAPACITY] = {0u};
    uint64_t result[MATRIX_CAPACITY] = {0u};
    char token[INPUT_TOKEN_CAPACITY];
    uint64_t parsed_size = 0u;
    bool saturated = false;
    int token_status;

    token_status = read_token(stdin, token, sizeof(token));
    if (token_status != 1 || parse_unsigned(token, &parsed_size) == 0 ||
        parsed_size == 0u || parsed_size > DAK_MESH4_MAX_NODES) {
        fputs("invalid node count\n", stderr);
        return EXIT_FAILURE;
    }

    const size_t node_count = (size_t)parsed_size;
    const size_t cell_count = node_count * node_count;

    for (size_t index = 0; index < cell_count; ++index) {
        uint64_t value = 0u;
        token_status = read_token(stdin, token, sizeof(token));
        if (token_status != 1 || parse_unsigned(token, &value) == 0) {
            fputs("invalid or incomplete adjacency matrix\n", stderr);
            return EXIT_FAILURE;
        }
        adjacency[index] = value;
    }

    token_status = read_token(stdin, token, sizeof(token));
    if (token_status != 0) {
        fputs("unexpected trailing matrix data\n", stderr);
        return EXIT_FAILURE;
    }

    const DakMesh4Status status = dak_mesh4_compute(
        adjacency, node_count, result, &saturated
    );
    if (status != DAK_MESH4_OK) {
        fputs("matrix calculation failed\n", stderr);
        return EXIT_FAILURE;
    }

    puts(saturated ? "SATURATED" : "EXACT");
    for (size_t row = 0; row < node_count; ++row) {
        for (size_t column = 0; column < node_count; ++column) {
            if (column != 0u) {
                putchar(' ');
            }
            printf("%" PRIu64, result[row * node_count + column]);
        }
        putchar('\n');
    }

    return EXIT_SUCCESS;
}
