#ifndef PYTYLIKI_GORN_H
#define PYTYLIKI_GORN_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_GORN_VERSION_MAJOR 0u
#define PL_GORN_VERSION_MINOR 1u
#define PL_GORN_REGISTRY_CAPACITY 32u
#define PL_GORN_IR_CAPACITY 128u
#define PL_GORN_ID_CAPACITY 32u
#define PL_GORN_NAME_CAPACITY 64u
#define PL_GORN_LABEL_CAPACITY 96u
#define PL_GORN_PROFILE_CAPACITY 64u
#define PL_GORN_EXPRESSION_CAPACITY 192u
#define PL_GORN_MAX_SOURCE_BYTES (1024u * 1024u)

typedef enum {
    PL_GORN_OK = 0,
    PL_GORN_INVALID_ARGUMENT = -1,
    PL_GORN_CAPACITY_EXCEEDED = -2,
    PL_GORN_DUPLICATE_ID = -3,
    PL_GORN_NOT_FOUND = -4,
    PL_GORN_PARSER_UNAVAILABLE = -5,
    PL_GORN_PARSE_FAILED = -6,
    PL_GORN_INVALID_IR = -7
} pl_gorn_status;

typedef enum {
    PL_GORN_MATURITY_PROFILE_ONLY = 0,
    PL_GORN_MATURITY_EXPERIMENTAL = 1,
    PL_GORN_MATURITY_VALIDATED_ADAPTER = 2
} pl_gorn_maturity;

enum {
    PL_GORN_CAP_SYMBOLIC = 1u << 0,
    PL_GORN_CAP_LOGICAL = 1u << 1,
    PL_GORN_CAP_GEOMETRIC = 1u << 2,
    PL_GORN_CAP_TENSORIAL = 1u << 3,
    PL_GORN_CAP_DIFFERENTIAL = 1u << 4,
    PL_GORN_CAP_DYNAMIC = 1u << 5,
    PL_GORN_CAP_PROOF = 1u << 6,
    PL_GORN_CAP_CUSTOM_NOTATION = 1u << 7,
    PL_GORN_CAP_COMPOSITE = 1u << 8,
    PL_GORN_CAP_META = 1u << 9
};

typedef enum {
    PL_GORN_NODE_MODULE = 1,
    PL_GORN_NODE_DECLARATION,
    PL_GORN_NODE_DEFINITION,
    PL_GORN_NODE_OPERATOR,
    PL_GORN_NODE_RELATION,
    PL_GORN_NODE_AXIOM,
    PL_GORN_NODE_THEOREM,
    PL_GORN_NODE_PROOF_STEP,
    PL_GORN_NODE_EXPRESSION,
    PL_GORN_NODE_LANGUAGE
} pl_gorn_node_kind;

typedef struct {
    int code;
    char message[192];
    size_t offset;
    size_t line;
    size_t column;
} pl_gorn_error;

struct pl_gorn_ir;
typedef int (*pl_gorn_parser_fn)(
    const char *source,
    size_t source_length,
    const char *dialect_id,
    struct pl_gorn_ir *output,
    pl_gorn_error *error);

typedef struct {
    char id[PL_GORN_ID_CAPACITY];
    char name[PL_GORN_LABEL_CAPACITY];
    char domain[PL_GORN_NAME_CAPACITY];
    char paradigm[PL_GORN_NAME_CAPACITY];
    char notation[PL_GORN_NAME_CAPACITY];
    char grammar_profile[PL_GORN_PROFILE_CAPACITY];
    char semantic_profile[PL_GORN_PROFILE_CAPACITY];
    pl_gorn_maturity maturity;
    uint32_t capabilities;
} pl_gorn_dialect;

typedef struct {
    pl_gorn_dialect dialects[PL_GORN_REGISTRY_CAPACITY];
    pl_gorn_parser_fn parsers[PL_GORN_REGISTRY_CAPACITY];
    size_t count;
} pl_gorn_registry;

typedef struct {
    pl_gorn_node_kind kind;
    char dialect_id[PL_GORN_ID_CAPACITY];
    char name[PL_GORN_NAME_CAPACITY];
    char expression[PL_GORN_EXPRESSION_CAPACITY];
    size_t source_offset;
    size_t source_length;
    size_t line;
    size_t column;
} pl_gorn_ir_node;

typedef struct pl_gorn_ir {
    pl_gorn_ir_node nodes[PL_GORN_IR_CAPACITY];
    size_t count;
} pl_gorn_ir;

/* Built-in entries describe intended language worlds; they do not imply parsers. */
int pl_gorn_registry_init(pl_gorn_registry *registry);
int pl_gorn_registry_register(
    pl_gorn_registry *registry,
    const pl_gorn_dialect *dialect,
    pl_gorn_parser_fn parser);
const pl_gorn_dialect *pl_gorn_registry_find(
    const pl_gorn_registry *registry,
    const char *dialect_id);
const pl_gorn_dialect *pl_gorn_registry_at(
    const pl_gorn_registry *registry,
    size_t index);
size_t pl_gorn_registry_count(const pl_gorn_registry *registry);
int pl_gorn_registry_has_parser(
    const pl_gorn_registry *registry,
    const char *dialect_id);

/* IR buffers are caller-owned and fixed-capacity; no allocation is performed. */
void pl_gorn_ir_init(pl_gorn_ir *ir);
int pl_gorn_ir_append(pl_gorn_ir *ir, const pl_gorn_ir_node *node);
int pl_gorn_ir_validate(
    const pl_gorn_registry *registry,
    const pl_gorn_ir *ir,
    pl_gorn_error *error);

/* A parser adapter returns PL_GORN_OK and appends nodes for its own dialect. */
int pl_gorn_parse(
    const pl_gorn_registry *registry,
    const char *dialect_id,
    const char *source,
    size_t source_length,
    pl_gorn_ir *output,
    pl_gorn_error *error);

const char *pl_gorn_maturity_name(pl_gorn_maturity maturity);
const char *pl_gorn_node_kind_name(pl_gorn_node_kind kind);
const char *pl_gorn_status_name(pl_gorn_status status);

#ifdef __cplusplus
}
#endif
#endif
