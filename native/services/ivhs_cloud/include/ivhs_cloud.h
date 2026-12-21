#ifndef IVHS_CLOUD_H
#define IVHS_CLOUD_H

#include <stddef.h>
#include <stdint.h>
#include <sqlite3.h>

#ifdef __cplusplus
extern "C" {
#endif

#define IVHS_CLOUD_ABI_VERSION 1u
#define IVHS_CLOUD_MAX_TOKENS 64u
#define IVHS_CLOUD_MAX_TOKEN 128u
#define IVHS_CLOUD_MAX_TENANT 64u
#define IVHS_CLOUD_MAX_SCOPES 96u
#define IVHS_CLOUD_MAX_BODY (1024u * 1024u)
#define IVHS_CLOUD_MAX_HEADERS (16u * 1024u)
#define IVHS_CLOUD_MAX_RESPONSE (2u * 1024u * 1024u)
#define IVHS_CLOUD_MAX_FUNCTIONS 64u
#define IVHS_CLOUD_MAX_EVENTS 256u

enum {
    IVHS_SCOPE_READ      = 1u << 0,
    IVHS_SCOPE_WRITE     = 1u << 1,
    IVHS_SCOPE_STORAGE   = 1u << 2,
    IVHS_SCOPE_FUNCTIONS = 1u << 3,
    IVHS_SCOPE_ADMIN     = 1u << 4
};

typedef struct {
    char token[IVHS_CLOUD_MAX_TOKEN + 1u];
    char tenant[IVHS_CLOUD_MAX_TENANT + 1u];
    uint32_t scopes;
} ivhs_token_record;

typedef struct {
    ivhs_token_record records[IVHS_CLOUD_MAX_TOKENS];
    size_t count;
} ivhs_auth_store;

typedef struct {
    sqlite3 *db;
    char db_path[512];
} ivhs_store;

struct ivhs_edge_context;
typedef struct {
    char name[64];
    void *handle;
    int (*invoke)(const struct ivhs_edge_context *ctx,
                  const uint8_t *input, size_t input_len,
                  uint8_t *output, size_t output_cap, size_t *output_len);
} ivhs_edge_function;

typedef struct {
    ivhs_edge_function functions[IVHS_CLOUD_MAX_FUNCTIONS];
    size_t count;
} ivhs_edge_registry;

typedef struct ivhs_edge_context {
    uint32_t abi_version;
    const char *tenant_id;
    const char *request_id;
    const char *function_name;
} ivhs_edge_context;

typedef struct {
    char method[8];
    char path[1024];
    char query[1024];
    char authorization[256];
    char content_type[128];
    size_t content_length;
    uint8_t *body;
} ivhs_http_request;

typedef struct {
    int status;
    char content_type[64];
    uint8_t *body;
    size_t body_len;
} ivhs_http_response;

typedef struct {
    char bind_address[64];
    uint16_t port;
    char db_path[512];
    char migration_dir[512];
    char token_file[512];
    char functions_dir[512];
} ivhs_config;

int ivhs_auth_load(ivhs_auth_store *store, const char *path, char *error, size_t error_cap);
const ivhs_token_record *ivhs_authenticate(const ivhs_auth_store *store, const char *authorization);
int ivhs_store_open(ivhs_store *store, const char *path, const char *migration_dir, char *error, size_t error_cap);
void ivhs_store_close(ivhs_store *store);
int ivhs_store_validate_json(ivhs_store *store, const uint8_t *json, size_t length);
int ivhs_store_put_record(ivhs_store *store, const char *tenant, const char *collection,
                          const char *id, const char *json, int64_t *version_out);
int ivhs_store_get_records(ivhs_store *store, const char *tenant, const char *collection,
                           const char *id, size_t limit, char *output, size_t output_cap,
                           size_t *output_len);
int ivhs_store_delete_record(ivhs_store *store, const char *tenant, const char *collection,
                             const char *id, int *deleted);
int ivhs_store_put_object(ivhs_store *store, const char *tenant, const char *bucket,
                          const char *key, const char *content_type,
                          const uint8_t *data, size_t len);
int ivhs_store_get_object(ivhs_store *store, const char *tenant, const char *bucket,
                          const char *key, uint8_t *data, size_t cap, size_t *len,
                          char *content_type, size_t content_type_cap);
int ivhs_store_events(ivhs_store *store, const char *tenant, int64_t after, size_t limit,
                      char *output, size_t output_cap, size_t *output_len);

int ivhs_edge_load_dir(ivhs_edge_registry *registry, const char *directory, char *error, size_t error_cap);
void ivhs_edge_unload(ivhs_edge_registry *registry);
int ivhs_edge_invoke(const ivhs_edge_registry *registry, const char *name,
                     const char *tenant, const uint8_t *input, size_t input_len,
                     uint8_t *output, size_t output_cap, size_t *output_len);

int ivhs_http_parse(const uint8_t *raw, size_t raw_len, ivhs_http_request *request,
                    size_t *consumed, char *error, size_t error_cap);
void ivhs_http_response_free(ivhs_http_response *response);
int ivhs_handle_request(ivhs_store *store, const ivhs_auth_store *auth,
                        const ivhs_edge_registry *edges, const ivhs_http_request *request,
                        ivhs_http_response *response);
void ivhs_secure_zero(void *memory, size_t length);
int ivhs_constant_time_equal(const char *left, const char *right);
uint64_t ivhs_hash64(const uint8_t *data, size_t length);
int ivhs_valid_name(const char *value, size_t max_length);

#ifdef __cplusplus
}
#endif
#endif