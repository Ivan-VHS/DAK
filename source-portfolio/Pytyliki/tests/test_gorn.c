#include "gorn.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int sample_parser(
    const char *source,
    size_t source_length,
    const char *dialect_id,
    pl_gorn_ir *output,
    pl_gorn_error *error) {
    pl_gorn_ir_node node;
    (void)error;
    if (source == NULL || source_length == 0u || dialect_id == NULL || output == NULL) return PL_GORN_PARSE_FAILED;
    memset(&node, 0, sizeof(node));
    node.kind = PL_GORN_NODE_EXPRESSION;
    (void)snprintf(node.dialect_id, sizeof(node.dialect_id), "%s", dialect_id);
    (void)snprintf(node.name, sizeof(node.name), "%s", "sample-expression");
    (void)snprintf(node.expression, sizeof(node.expression), "%.*s",
                   (int)(source_length < sizeof(node.expression) - 1u
                       ? source_length : sizeof(node.expression) - 1u), source);
    node.source_offset = 0u;
    node.source_length = source_length;
    node.line = 1u;
    node.column = 1u;
    return pl_gorn_ir_append(output, &node);
}


static int failing_parser(
    const char *source,
    size_t source_length,
    const char *dialect_id,
    pl_gorn_ir *output,
    pl_gorn_error *error) {
    pl_gorn_ir_node node;
    (void)error;
    if (source == NULL || source_length == 0u || dialect_id == NULL || output == NULL)
        return PL_GORN_PARSE_FAILED;
    memset(&node, 0, sizeof(node));
    node.kind = PL_GORN_NODE_EXPRESSION;
    (void)snprintf(node.dialect_id, sizeof(node.dialect_id), "%s", dialect_id);
    (void)snprintf(node.name, sizeof(node.name), "%s", "staged-only");
    (void)snprintf(node.expression, sizeof(node.expression), "%s", "temporary");
    node.line = 1u;
    node.column = 1u;
    if (pl_gorn_ir_append(output, &node) != PL_GORN_OK) return PL_GORN_PARSE_FAILED;
    return PL_GORN_PARSE_FAILED;
}

static pl_gorn_dialect custom_dialect(void) {
    pl_gorn_dialect dialect;
    memset(&dialect, 0, sizeof(dialect));
    (void)snprintf(dialect.id, sizeof(dialect.id), "%s", "test.custom");
    (void)snprintf(dialect.name, sizeof(dialect.name), "%s", "Test custom grammar");
    (void)snprintf(dialect.domain, sizeof(dialect.domain), "%s", "test");
    (void)snprintf(dialect.paradigm, sizeof(dialect.paradigm), "%s", "test-specific");
    (void)snprintf(dialect.notation, sizeof(dialect.notation), "%s", "custom");
    (void)snprintf(dialect.grammar_profile, sizeof(dialect.grammar_profile), "%s", "test-grammar-v1");
    (void)snprintf(dialect.semantic_profile, sizeof(dialect.semantic_profile), "%s", "test-semantics-v1");
    dialect.maturity = PL_GORN_MATURITY_EXPERIMENTAL;
    dialect.capabilities = PL_GORN_CAP_CUSTOM_NOTATION | PL_GORN_CAP_COMPOSITE;
    return dialect;
}

static void test_builtin_profiles(void) {
    pl_gorn_registry registry;
    const pl_gorn_dialect *nij;
    assert(pl_gorn_registry_init(&registry) == PL_GORN_OK);
    assert(pl_gorn_registry_count(&registry) >= 20u);
    nij = pl_gorn_registry_find(&registry, "math.nijenhuis");
    assert(nij != NULL);
    assert(strcmp(nij->domain, "differential-geometry") == 0);
    assert(nij->maturity == PL_GORN_MATURITY_PROFILE_ONLY);
    assert(!pl_gorn_registry_has_parser(&registry, "math.nijenhuis"));
    assert(pl_gorn_registry_at(&registry, pl_gorn_registry_count(&registry)) == NULL);
}

static void test_custom_parser_and_transactional_ir(void) {
    pl_gorn_registry registry;
    pl_gorn_dialect dialect = custom_dialect();
    pl_gorn_ir ir;
    pl_gorn_error error = {0};
    assert(pl_gorn_registry_init(&registry) == PL_GORN_OK);
    assert(pl_gorn_registry_register(&registry, &dialect, sample_parser) == PL_GORN_OK);
    assert(pl_gorn_registry_has_parser(&registry, "test.custom"));
    assert(pl_gorn_registry_register(&registry, &dialect, sample_parser) == PL_GORN_DUPLICATE_ID);

    pl_gorn_ir_init(&ir);
    assert(pl_gorn_parse(&registry, "test.custom", "x + y", 5u, &ir, &error) == PL_GORN_OK);
    assert(ir.count == 1u);
    assert(strcmp(ir.nodes[0].dialect_id, "test.custom") == 0);
    assert(strcmp(ir.nodes[0].expression, "x + y") == 0);
    assert(pl_gorn_ir_validate(&registry, &ir, &error) == PL_GORN_OK);
}


static void test_failed_parser_does_not_commit_staged_nodes(void) {
    pl_gorn_registry registry;
    pl_gorn_dialect dialect = custom_dialect();
    pl_gorn_ir ir;
    pl_gorn_error error = {0};
    assert(pl_gorn_registry_init(&registry) == PL_GORN_OK);
    (void)snprintf(dialect.id, sizeof(dialect.id), "%s", "test.failing");
    assert(pl_gorn_registry_register(&registry, &dialect, failing_parser) == PL_GORN_OK);
    pl_gorn_ir_init(&ir);
    assert(pl_gorn_parse(&registry, "test.failing", "a + b", 5u, &ir, &error)
           == PL_GORN_PARSE_FAILED);
    assert(ir.count == 0u);
}

static void test_profiles_without_parsers_are_not_executable(void) {
    pl_gorn_registry registry;
    pl_gorn_ir ir;
    pl_gorn_error error = {0};
    assert(pl_gorn_registry_init(&registry) == PL_GORN_OK);
    pl_gorn_ir_init(&ir);
    assert(pl_gorn_parse(&registry, "math.nijenhuis", "N(L)=0", 6u, &ir, &error)
           == PL_GORN_PARSER_UNAVAILABLE);
    assert(ir.count == 0u);
    assert(error.code == PL_GORN_PARSER_UNAVAILABLE);
}

static void test_invalid_ir_is_rejected(void) {
    pl_gorn_registry registry;
    pl_gorn_ir ir;
    pl_gorn_ir_node node;
    pl_gorn_error error = {0};
    assert(pl_gorn_registry_init(&registry) == PL_GORN_OK);
    pl_gorn_ir_init(&ir);
    memset(&node, 0, sizeof(node));
    node.kind = PL_GORN_NODE_THEOREM;
    (void)snprintf(node.dialect_id, sizeof(node.dialect_id), "%s", "unknown.dialect");
    (void)snprintf(node.name, sizeof(node.name), "%s", "claim");
    (void)snprintf(node.expression, sizeof(node.expression), "%s", "P implies Q");
    node.line = 1u;
    node.column = 1u;
    assert(pl_gorn_ir_append(&ir, &node) == PL_GORN_OK);
    assert(pl_gorn_ir_validate(&registry, &ir, &error) == PL_GORN_NOT_FOUND);
    assert(strstr(error.message, "unregistered") != NULL);
}


static int out_of_range_span_parser(
    const char *source,
    size_t source_length,
    const char *dialect_id,
    pl_gorn_ir *output,
    pl_gorn_error *error) {
    pl_gorn_ir_node node;
    (void)source;
    (void)source_length;
    (void)error;
    memset(&node, 0, sizeof(node));
    node.kind = PL_GORN_NODE_EXPRESSION;
    (void)snprintf(node.dialect_id, sizeof(node.dialect_id), "%s", dialect_id);
    (void)snprintf(node.name, sizeof(node.name), "%s", "outside-source");
    node.source_offset = 4u;
    node.source_length = 2u;
    node.line = 1u;
    node.column = 1u;
    return pl_gorn_ir_append(output, &node);
}

static void test_parser_source_span_must_fit_input(void) {
    pl_gorn_registry registry;
    pl_gorn_dialect dialect = custom_dialect();
    pl_gorn_ir ir;
    pl_gorn_error error = {0};
    assert(pl_gorn_registry_init(&registry) == PL_GORN_OK);
    (void)snprintf(dialect.id, sizeof(dialect.id), "%s", "test.bad-span");
    assert(pl_gorn_registry_register(&registry, &dialect, out_of_range_span_parser) == PL_GORN_OK);
    pl_gorn_ir_init(&ir);
    assert(pl_gorn_parse(&registry, "test.bad-span", "abcde", 5u, &ir, &error)
           == PL_GORN_INVALID_IR);
    assert(ir.count == 0u);
    assert(strstr(error.message, "outside its input") != NULL);
}

static void test_ir_capacity_and_source_span(void) {
    pl_gorn_ir ir;
    pl_gorn_ir_node node;
    size_t i;
    pl_gorn_ir_init(&ir);
    memset(&node, 0, sizeof(node));
    node.kind = PL_GORN_NODE_EXPRESSION;
    (void)snprintf(node.dialect_id, sizeof(node.dialect_id), "%s", "core.symbolic");
    (void)snprintf(node.name, sizeof(node.name), "%s", "x");
    (void)snprintf(node.expression, sizeof(node.expression), "%s", "x");
    node.line = 1u;
    node.column = 1u;
    node.source_offset = SIZE_MAX;
    node.source_length = 1u;
    assert(pl_gorn_ir_append(&ir, &node) == PL_GORN_INVALID_ARGUMENT);
    node.source_offset = 0u;
    node.source_length = 0u;
    for (i = 0u; i < PL_GORN_IR_CAPACITY; ++i)
        assert(pl_gorn_ir_append(&ir, &node) == PL_GORN_OK);
    assert(pl_gorn_ir_append(&ir, &node) == PL_GORN_CAPACITY_EXCEEDED);
}

int main(void) {
    test_builtin_profiles();
    test_custom_parser_and_transactional_ir();
    test_failed_parser_does_not_commit_staged_nodes();
    test_profiles_without_parsers_are_not_executable();
    test_invalid_ir_is_rejected();
    test_parser_source_span_must_fit_input();
    test_ir_capacity_and_source_span();
    return 0;
}
