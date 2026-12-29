/*
 * Copyright 2026 Ivan-VHS
 * K3 semantics adapted from Ivan-VHS/Kaskad revision
 * 4bdd61024e8f719222d1cda4651294b9e16c23ec.
 * This bounded C11 rewrite replaces arbitrary-precision integers with
 * checked signed-int64 arithmetic and fixed-size caller-owned buffers.
 * Modified file redistributed under Apache-2.0; see licenses/Kaskad-APACHE-2.0.txt.
 * SPDX-License-Identifier: Apache-2.0
 */
#include "k3.h"

#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int parse_decimal(const char *text, int64_t *value)
{
    char *end = NULL;
    intmax_t parsed;

    if (text == NULL || value == NULL || text[0] == '\0') return 0;
    if (text[0] != '-' && (text[0] < '0' || text[0] > '9')) return 0;
    errno = 0;
    parsed = strtoimax(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0'
        || parsed < (intmax_t)INT64_MIN || parsed > (intmax_t)INT64_MAX) {
        return 0;
    }
    *value = (int64_t)parsed;
    return 1;
}

static int parse_word(const char *text, int64_t *value)
{
    const pl_k3_status status = pl_k3_parse(text, value);
    if (status == PL_K3_OK) return 1;
    fprintf(stderr, "pytyliki-k3: %s: %s\n",
            pl_k3_status_name(status), text != NULL ? text : "(null)");
    return 0;
}

static int emit_result(const char *operation, int64_t value)
{
    char word[PL_K3_WORD_CAPACITY];
    const pl_k3_status status = pl_k3_format(value, word, sizeof(word));
    if (status != PL_K3_OK) {
        fprintf(stderr, "pytyliki-k3: format failed: %s\n", pl_k3_status_name(status));
        return 1;
    }
    printf("{\"schema\":\"pytyliki.k3.result.v1\","
           "\"operation\":\"%s\",\"word\":\"%s\","
           "\"decimal\":\"%" PRId64 "\","
           "\"domain\":\"signed-int64\",\"exact_within_domain\":true}\n",
           operation, word, value);
    return 0;
}

static void print_usage(FILE *out)
{
    fputs(
        "Pytyliki K3 — bounded exact radix-1000 arithmetic\n"
        "Usage:\n"
        "  pytyliki-k3 parse WORD\n"
        "  pytyliki-k3 format DECIMAL\n"
        "  pytyliki-k3 add LEFT RIGHT\n"
        "  pytyliki-k3 sub LEFT RIGHT\n"
        "  pytyliki-k3 mul LEFT RIGHT\n"
        "  pytyliki-k3 check WORD\n"
        "  pytyliki-k3 --version\n"
        "\n"
        "WORD uses strict canonical K3 syntax. K3-PAD and K3-RAW are not\n"
        "accepted by this strict entry point. Values are limited to int64.\n",
        out);
}

int main(int argc, char **argv)
{
    int64_t left = 0;
    int64_t right = 0;
    int64_t result = 0;
    const char *operation;

    if (argc == 2 && (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0)) {
        print_usage(stdout);
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        puts("pytyliki-k3 1.0.0 (K3 radix 1000; signed int64 domain)");
        return 0;
    }
    if (argc < 2) {
        print_usage(stderr);
        return 2;
    }

    operation = argv[1];
    if (strcmp(operation, "parse") == 0 || strcmp(operation, "check") == 0) {
        if (argc != 3) {
            print_usage(stderr);
            return 2;
        }
        if (!parse_word(argv[2], &result)) return 1;
        return emit_result(operation, result);
    }
    if (strcmp(operation, "format") == 0) {
        if (argc != 3) {
            print_usage(stderr);
            return 2;
        }
        if (!parse_decimal(argv[2], &result)) {
            fputs("pytyliki-k3: decimal input is outside the signed int64 domain\n", stderr);
            return 1;
        }
        return emit_result(operation, result);
    }
    if (strcmp(operation, "add") != 0
        && strcmp(operation, "sub") != 0
        && strcmp(operation, "mul") != 0) {
        fprintf(stderr, "pytyliki-k3: unknown operation: %s\n", operation);
        print_usage(stderr);
        return 2;
    }
    if (argc != 4) {
        print_usage(stderr);
        return 2;
    }
    if (!parse_word(argv[2], &left) || !parse_word(argv[3], &right)) return 1;

    {
        pl_k3_status status;
        if (strcmp(operation, "add") == 0) {
            status = pl_k3_add(left, right, &result);
        } else if (strcmp(operation, "sub") == 0) {
            status = pl_k3_subtract(left, right, &result);
        } else {
            status = pl_k3_multiply(left, right, &result);
        }
        if (status != PL_K3_OK) {
            fprintf(stderr, "pytyliki-k3: arithmetic %s\n", pl_k3_status_name(status));
            return 1;
        }
    }
    return emit_result(operation, result);
}
