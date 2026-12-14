#include "ivhs_cloud.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static void trim(char *s) {
    size_t n;
    char *p = s;
    while (*p != '\0' && isspace((unsigned char)*p)) ++p;
    if (p != s) memmove(s, p, strlen(p) + 1u);
    n = strlen(s);
    while (n > 0u && isspace((unsigned char)s[n - 1u])) s[--n] = '\0';
}

static uint32_t parse_scopes(const char *s) {
    uint32_t scopes = 0u;
    char copy[IVHS_CLOUD_MAX_SCOPES];
    char *save = NULL, *part;
    if (strlen(s) >= sizeof(copy)) return 0u;
    (void)snprintf(copy, sizeof(copy), "%s", s);
    part = strtok_r(copy, ",", &save);
    while (part != NULL) {
        trim(part);
        if (strcmp(part, "read") == 0) scopes |= IVHS_SCOPE_READ;
        else if (strcmp(part, "write") == 0) scopes |= IVHS_SCOPE_WRITE;
        else if (strcmp(part, "storage") == 0) scopes |= IVHS_SCOPE_STORAGE;
        else if (strcmp(part, "functions") == 0) scopes |= IVHS_SCOPE_FUNCTIONS;
        else if (strcmp(part, "admin") == 0) scopes |= IVHS_SCOPE_ADMIN;
        else return 0u;
        part = strtok_r(NULL, ",", &save);
    }
    return scopes;
}

int ivhs_auth_load(ivhs_auth_store *store, const char *path, char *error, size_t error_cap) {
    FILE *file;
    char line[512];
    size_t line_no = 0u;
    if (store == NULL || path == NULL) return -1;
    memset(store, 0, sizeof(*store));
    file = fopen(path, "r");
    if (file == NULL) {
        if (error != NULL && error_cap > 0u) (void)snprintf(error, error_cap, "cannot open token file: %s", path);
        return -1;
    }
    while (fgets(line, sizeof(line), file) != NULL) {
        char *save = NULL, *token, *tenant, *scopes;
        ++line_no;
        trim(line);
        if (line[0] == '\0' || line[0] == '#') continue;
        token = strtok_r(line, " \t", &save);
        tenant = strtok_r(NULL, " \t", &save);
        scopes = strtok_r(NULL, " \t", &save);
        if (token == NULL || tenant == NULL || scopes == NULL || strtok_r(NULL, " \t", &save) != NULL ||
            strlen(token) > IVHS_CLOUD_MAX_TOKEN || !ivhs_valid_name(tenant, IVHS_CLOUD_MAX_TENANT) ||
            store->count >= IVHS_CLOUD_MAX_TOKENS) {
            if (error != NULL && error_cap > 0u) (void)snprintf(error, error_cap, "invalid token file line %zu", line_no);
            (void)fclose(file); ivhs_secure_zero(store, sizeof(*store)); return -1;
        }
        {
            uint32_t parsed = parse_scopes(scopes);
            if (parsed == 0u) {
                if (error != NULL && error_cap > 0u) (void)snprintf(error, error_cap, "invalid scopes on token file line %zu", line_no);
                (void)fclose(file); ivhs_secure_zero(store, sizeof(*store)); return -1;
            }
            (void)snprintf(store->records[store->count].token, sizeof(store->records[store->count].token), "%s", token);
            (void)snprintf(store->records[store->count].tenant, sizeof(store->records[store->count].tenant), "%s", tenant);
            store->records[store->count].scopes = parsed;
            ++store->count;
        }
    }
    if (ferror(file) || store->count == 0u) {
        if (error != NULL && error_cap > 0u) (void)snprintf(error, error_cap, "token file is empty or unreadable");
        (void)fclose(file); ivhs_secure_zero(store, sizeof(*store)); return -1;
    }
    (void)fclose(file);
    return 0;
}

const ivhs_token_record *ivhs_authenticate(const ivhs_auth_store *store, const char *authorization) {
    const char *token;
    size_t i;
    if (store == NULL || authorization == NULL || strncmp(authorization, "Bearer ", 7u) != 0) return NULL;
    token = authorization + 7u;
    if (*token == '\0' || strlen(token) > IVHS_CLOUD_MAX_TOKEN) return NULL;
    for (i = 0u; i < store->count; ++i) {
        if (ivhs_constant_time_equal(store->records[i].token, token)) return &store->records[i];
    }
    return NULL;
}