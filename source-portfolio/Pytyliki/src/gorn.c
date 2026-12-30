#include "gorn.h"

#include <stdio.h>
#include <string.h>

#define GORN_ALL_CAPABILITIES ((uint32_t)((1u << 10) - 1u))

#define GORN_DIALECT(ID, NAME, DOMAIN, PARADIGM, NOTATION, GRAMMAR, SEMANTICS, CAPS) \
    { ID, NAME, DOMAIN, PARADIGM, NOTATION, GRAMMAR, SEMANTICS, \
      PL_GORN_MATURITY_PROFILE_ONLY, CAPS }

static const pl_gorn_dialect builtin_dialects[] = {
    GORN_DIALECT("core.symbolic", "Symbolic expressions", "cross-domain", "symbolic", "operator", "symbolic-expression-v1", "typed-expression-v1", PL_GORN_CAP_SYMBOLIC | PL_GORN_CAP_CUSTOM_NOTATION),
    GORN_DIALECT("core.logical", "Formal logic", "logic", "declarative", "predicate", "logical-formula-v1", "formal-logic-v1", PL_GORN_CAP_LOGICAL | PL_GORN_CAP_PROOF),
    GORN_DIALECT("core.geometric", "Geometric notation", "geometry", "geometric", "coordinate-and-invariant", "geometry-grammar-v1", "geometric-objects-v1", PL_GORN_CAP_GEOMETRIC | PL_GORN_CAP_CUSTOM_NOTATION),
    GORN_DIALECT("core.tensorial", "Tensor notation", "tensor-calculus", "tensorial", "indexed", "tensor-grammar-v1", "tensor-contraction-v1", PL_GORN_CAP_TENSORIAL | PL_GORN_CAP_DIFFERENTIAL),
    GORN_DIALECT("core.dynamic", "Evolution and flow notation", "dynamics", "flow-oriented", "evolutionary", "flow-grammar-v1", "dynamical-system-v1", PL_GORN_CAP_DYNAMIC | PL_GORN_CAP_DIFFERENTIAL),
    GORN_DIALECT("core.proof", "Proof language", "formal-verification", "proof-oriented", "tactic-and-term", "proof-grammar-v1", "proof-kernel-v1", PL_GORN_CAP_LOGICAL | PL_GORN_CAP_PROOF),
    GORN_DIALECT("core.freeform", "User-defined grammar", "user-defined", "user-defined", "user-defined", "external-grammar-profile", "explicit-semantic-profile", PL_GORN_CAP_CUSTOM_NOTATION),
    GORN_DIALECT("core.mixed", "Mixed dialect composition", "cross-domain", "polyparadigm", "mixed", "composite-grammar-v1", "shared-ir-v1", PL_GORN_CAP_COMPOSITE | PL_GORN_CAP_CUSTOM_NOTATION),
    GORN_DIALECT("core.custom", "Custom mathematical notation", "user-defined", "user-defined", "custom-symbolic", "custom-grammar-profile", "explicit-semantic-profile", PL_GORN_CAP_CUSTOM_NOTATION),
    GORN_DIALECT("core.meta", "Grammar and language metamodel", "metaprogramming", "reflective", "grammatical", "grammar-definition-v1", "language-metamodel-v1", PL_GORN_CAP_META | PL_GORN_CAP_COMPOSITE),
    GORN_DIALECT("core.self", "GORN self-description", "language-kernel", "reflective", "self-describing", "self-grammar-profile", "self-hosting-boundary-v1", PL_GORN_CAP_META | PL_GORN_CAP_LOGICAL),
    GORN_DIALECT("math.algebra", "Algebraic structures", "algebra", "algebraic", "symbolic-and-operator", "algebra-grammar-v1", "algebraic-structures-v1", PL_GORN_CAP_SYMBOLIC),
    GORN_DIALECT("math.geometry", "Differential and general geometry", "geometry", "geometric", "coordinate-and-invariant", "differential-geometry-v1", "smooth-geometry-v1", PL_GORN_CAP_GEOMETRIC | PL_GORN_CAP_DIFFERENTIAL),
    GORN_DIALECT("math.nijenhuis", "Nijenhuis geometry", "differential-geometry", "operator-geometric", "tensor-and-bracket", "nijenhuis-grammar-profile-v1", "nijenhuis-operator-model-v1", PL_GORN_CAP_GEOMETRIC | PL_GORN_CAP_TENSORIAL | PL_GORN_CAP_DIFFERENTIAL),
    GORN_DIALECT("math.poisson", "Poisson geometry", "geometric-algebra", "bracket-oriented", "bracket", "poisson-grammar-v1", "poisson-bivector-v1", PL_GORN_CAP_GEOMETRIC | PL_GORN_CAP_TENSORIAL),
    GORN_DIALECT("math.hamiltonian", "Hamiltonian mechanics", "mathematical-physics", "hamiltonian", "symplectic-and-flow", "hamiltonian-grammar-v1", "hamiltonian-system-v1", PL_GORN_CAP_GEOMETRIC | PL_GORN_CAP_DYNAMIC),
    GORN_DIALECT("math.integrable", "Integrable systems", "mathematical-physics", "spectral-and-evolutionary", "lax-and-flow", "integrable-grammar-v1", "integrable-system-v1", PL_GORN_CAP_DYNAMIC | PL_GORN_CAP_DIFFERENTIAL | PL_GORN_CAP_SYMBOLIC),
    GORN_DIALECT("math.pde", "Partial differential equations", "analysis", "differential", "equation-oriented", "pde-grammar-v1", "differential-operator-v1", PL_GORN_CAP_DIFFERENTIAL | PL_GORN_CAP_SYMBOLIC),
    GORN_DIALECT("math.cohomology", "Cohomology and complexes", "algebraic-topology", "complex-oriented", "graded-and-chain", "cohomology-grammar-v1", "chain-complex-v1", PL_GORN_CAP_LOGICAL | PL_GORN_CAP_SYMBOLIC),
    GORN_DIALECT("math.category", "Category theory", "foundations", "morphism-oriented", "diagrammatic", "category-grammar-v1", "category-theory-v1", PL_GORN_CAP_LOGICAL | PL_GORN_CAP_COMPOSITE),
    GORN_DIALECT("math.number_theory", "Number theory", "arithmetic", "arithmetic", "positional-and-symbolic", "number-theory-grammar-v1", "exact-arithmetic-profile-v1", PL_GORN_CAP_SYMBOLIC)
};

static int set_error(
    pl_gorn_error *error,
    pl_gorn_status code,
    size_t offset,
    size_t line,
    size_t column,
    const char *message) {
    if (error != NULL) {
        error->code = (int)code;
        (void)snprintf(error->message, sizeof(error->message), "%s", message);
        error->offset = offset;
        error->line = line;
        error->column = column;
    }
    return (int)code;
}

static void clear_error(pl_gorn_error *error) {
    if (error != NULL) memset(error, 0, sizeof(*error));
}

static int fixed_text_valid(const char *text, size_t capacity, int allow_empty) {
    const char *terminator;
    if (text == NULL || capacity == 0u) return 0;
    terminator = (const char *)memchr(text, '\0', capacity);
    if (terminator == NULL) return 0;
    return allow_empty || terminator != text;
}

static int valid_identifier(const char *text, size_t capacity) {
    size_t i;
    if (!fixed_text_valid(text, capacity, 0)) return 0;
    for (i = 0u; text[i] != '\0'; ++i) {
        const unsigned char ch = (unsigned char)text[i];
        if (!((ch >= 'a' && ch <= 'z') ||
              (ch >= '0' && ch <= '9') ||
              ch == '.' || ch == '_' || ch == '-')) return 0;
    }
    return 1;
}

static int valid_dialect(const pl_gorn_dialect *dialect) {
    if (dialect == NULL ||
        !valid_identifier(dialect->id, sizeof(dialect->id)) ||
        !fixed_text_valid(dialect->name, sizeof(dialect->name), 0) ||
        !fixed_text_valid(dialect->domain, sizeof(dialect->domain), 0) ||
        !fixed_text_valid(dialect->paradigm, sizeof(dialect->paradigm), 0) ||
        !fixed_text_valid(dialect->notation, sizeof(dialect->notation), 0) ||
        !fixed_text_valid(dialect->grammar_profile, sizeof(dialect->grammar_profile), 0) ||
        !fixed_text_valid(dialect->semantic_profile, sizeof(dialect->semantic_profile), 0) ||
        dialect->maturity < PL_GORN_MATURITY_PROFILE_ONLY ||
        dialect->maturity > PL_GORN_MATURITY_VALIDATED_ADAPTER ||
        (dialect->capabilities & ~GORN_ALL_CAPABILITIES) != 0u) return 0;
    return 1;
}

int pl_gorn_registry_init(pl_gorn_registry *registry) {
    size_t count = sizeof(builtin_dialects) / sizeof(builtin_dialects[0]);
    if (registry == NULL || count > PL_GORN_REGISTRY_CAPACITY) return PL_GORN_INVALID_ARGUMENT;
    memset(registry, 0, sizeof(*registry));
    memcpy(registry->dialects, builtin_dialects, count * sizeof(*builtin_dialects));
    registry->count = count;
    return PL_GORN_OK;
}

int pl_gorn_registry_register(
    pl_gorn_registry *registry,
    const pl_gorn_dialect *dialect,
    pl_gorn_parser_fn parser) {
    if (registry == NULL || !valid_dialect(dialect) || registry->count > PL_GORN_REGISTRY_CAPACITY)
        return PL_GORN_INVALID_ARGUMENT;
    if (pl_gorn_registry_find(registry, dialect->id) != NULL) return PL_GORN_DUPLICATE_ID;
    if (registry->count == PL_GORN_REGISTRY_CAPACITY) return PL_GORN_CAPACITY_EXCEEDED;
    registry->dialects[registry->count] = *dialect;
    registry->parsers[registry->count] = parser;
    ++registry->count;
    return PL_GORN_OK;
}

const pl_gorn_dialect *pl_gorn_registry_find(
    const pl_gorn_registry *registry,
    const char *dialect_id) {
    size_t i;
    if (registry == NULL || dialect_id == NULL || registry->count > PL_GORN_REGISTRY_CAPACITY) return NULL;
    for (i = 0u; i < registry->count; ++i)
        if (strcmp(registry->dialects[i].id, dialect_id) == 0) return &registry->dialects[i];
    return NULL;
}

const pl_gorn_dialect *pl_gorn_registry_at(
    const pl_gorn_registry *registry,
    size_t index) {
    if (registry == NULL || registry->count > PL_GORN_REGISTRY_CAPACITY || index >= registry->count)
        return NULL;
    return &registry->dialects[index];
}

size_t pl_gorn_registry_count(const pl_gorn_registry *registry) {
    if (registry == NULL || registry->count > PL_GORN_REGISTRY_CAPACITY) return 0u;
    return registry->count;
}

int pl_gorn_registry_has_parser(
    const pl_gorn_registry *registry,
    const char *dialect_id) {
    size_t i;
    if (registry == NULL || dialect_id == NULL || registry->count > PL_GORN_REGISTRY_CAPACITY) return 0;
    for (i = 0u; i < registry->count; ++i)
        if (strcmp(registry->dialects[i].id, dialect_id) == 0) return registry->parsers[i] != NULL;
    return 0;
}

void pl_gorn_ir_init(pl_gorn_ir *ir) {
    if (ir != NULL) memset(ir, 0, sizeof(*ir));
}

static int valid_node(const pl_gorn_ir_node *node) {
    if (node == NULL ||
        node->kind < PL_GORN_NODE_MODULE ||
        node->kind > PL_GORN_NODE_LANGUAGE ||
        !valid_identifier(node->dialect_id, sizeof(node->dialect_id)) ||
        !fixed_text_valid(node->name, sizeof(node->name), 0) ||
        !fixed_text_valid(node->expression, sizeof(node->expression), 1) ||
        node->line == 0u || node->column == 0u ||
        node->source_offset > SIZE_MAX - node->source_length) return 0;
    return 1;
}

int pl_gorn_ir_append(pl_gorn_ir *ir, const pl_gorn_ir_node *node) {
    if (ir == NULL || node == NULL || ir->count > PL_GORN_IR_CAPACITY || !valid_node(node))
        return PL_GORN_INVALID_ARGUMENT;
    if (ir->count == PL_GORN_IR_CAPACITY) return PL_GORN_CAPACITY_EXCEEDED;
    ir->nodes[ir->count++] = *node;
    return PL_GORN_OK;
}

int pl_gorn_ir_validate(
    const pl_gorn_registry *registry,
    const pl_gorn_ir *ir,
    pl_gorn_error *error) {
    size_t i;
    clear_error(error);
    if (registry == NULL || ir == NULL ||
        registry->count > PL_GORN_REGISTRY_CAPACITY ||
        ir->count > PL_GORN_IR_CAPACITY)
        return set_error(error, PL_GORN_INVALID_ARGUMENT, 0u, 0u, 0u, "registry and bounded IR are required");
    for (i = 0u; i < ir->count; ++i) {
        const pl_gorn_ir_node *node = &ir->nodes[i];
        if (!valid_node(node))
            return set_error(error, PL_GORN_INVALID_IR, node->source_offset,
                             node->line, node->column, "IR node has invalid fields or source span");
        if (pl_gorn_registry_find(registry, node->dialect_id) == NULL)
            return set_error(error, PL_GORN_NOT_FOUND, node->source_offset,
                             node->line, node->column, "IR node refers to an unregistered dialect");
    }
    return PL_GORN_OK;
}

int pl_gorn_parse(
    const pl_gorn_registry *registry,
    const char *dialect_id,
    const char *source,
    size_t source_length,
    pl_gorn_ir *output,
    pl_gorn_error *error) {
    const pl_gorn_dialect *dialect;
    pl_gorn_parser_fn parser = NULL;
    pl_gorn_ir staged;
    pl_gorn_error parser_error = {0};
    size_t i;
    int validation_status;

    clear_error(error);
    if (registry == NULL || dialect_id == NULL || source == NULL || output == NULL ||
        source_length == 0u || source_length > PL_GORN_MAX_SOURCE_BYTES ||
        registry->count > PL_GORN_REGISTRY_CAPACITY || output->count > PL_GORN_IR_CAPACITY)
        return set_error(error, PL_GORN_INVALID_ARGUMENT, 0u, 0u, 0u,
                         "a registered dialect, source and bounded output are required");
    validation_status = pl_gorn_ir_validate(registry, output, error);
    if (validation_status != PL_GORN_OK) return validation_status;

    dialect = pl_gorn_registry_find(registry, dialect_id);
    if (dialect == NULL)
        return set_error(error, PL_GORN_NOT_FOUND, 0u, 0u, 0u, "dialect is not registered");

    for (i = 0u; i < registry->count; ++i) {
        if (strcmp(registry->dialects[i].id, dialect_id) == 0) {
            parser = registry->parsers[i];
            break;
        }
    }
    if (parser == NULL)
        return set_error(error, PL_GORN_PARSER_UNAVAILABLE, 0u, 0u, 0u,
                         "dialect profile exists but has no registered parser adapter");

    pl_gorn_ir_init(&staged);
    if (parser(source, source_length, dialect_id, &staged, &parser_error) != PL_GORN_OK) {
        if (error != NULL) {
            if (parser_error.code != 0) *error = parser_error;
            else (void)set_error(error, PL_GORN_PARSE_FAILED, 0u, 0u, 0u, "dialect parser rejected the source");
        }
        return PL_GORN_PARSE_FAILED;
    }
    if (staged.count == 0u || pl_gorn_ir_validate(registry, &staged, error) != PL_GORN_OK)
        return set_error(error, PL_GORN_INVALID_IR, 0u, 0u, 0u,
                         "parser returned an empty or invalid canonical IR");
    for (i = 0u; i < staged.count; ++i) {
        const pl_gorn_ir_node *node = &staged.nodes[i];
        if (strcmp(node->dialect_id, dialect_id) != 0)
            return set_error(error, PL_GORN_INVALID_IR, node->source_offset,
                             node->line, node->column,
                             "parser adapter emitted a node for another dialect");
        if (node->source_offset > source_length ||
            node->source_length > source_length - node->source_offset)
            return set_error(error, PL_GORN_INVALID_IR, node->source_offset,
                             node->line, node->column,
                             "parser adapter emitted a source span outside its input");
    }
    if (staged.count > PL_GORN_IR_CAPACITY - output->count)
        return set_error(error, PL_GORN_CAPACITY_EXCEEDED, 0u, 0u, 0u,
                         "canonical IR output capacity would be exceeded");

    memcpy(output->nodes + output->count, staged.nodes, staged.count * sizeof(staged.nodes[0]));
    output->count += staged.count;
    return PL_GORN_OK;
}

const char *pl_gorn_maturity_name(pl_gorn_maturity maturity) {
    switch (maturity) {
    case PL_GORN_MATURITY_PROFILE_ONLY: return "profile-only";
    case PL_GORN_MATURITY_EXPERIMENTAL: return "experimental";
    case PL_GORN_MATURITY_VALIDATED_ADAPTER: return "validated-adapter";
    default: return "unknown";
    }
}

const char *pl_gorn_node_kind_name(pl_gorn_node_kind kind) {
    switch (kind) {
    case PL_GORN_NODE_MODULE: return "module";
    case PL_GORN_NODE_DECLARATION: return "declaration";
    case PL_GORN_NODE_DEFINITION: return "definition";
    case PL_GORN_NODE_OPERATOR: return "operator";
    case PL_GORN_NODE_RELATION: return "relation";
    case PL_GORN_NODE_AXIOM: return "axiom";
    case PL_GORN_NODE_THEOREM: return "theorem";
    case PL_GORN_NODE_PROOF_STEP: return "proof-step";
    case PL_GORN_NODE_EXPRESSION: return "expression";
    case PL_GORN_NODE_LANGUAGE: return "language";
    default: return "unknown";
    }
}

const char *pl_gorn_status_name(pl_gorn_status status) {
    switch (status) {
    case PL_GORN_OK: return "ok";
    case PL_GORN_INVALID_ARGUMENT: return "invalid-argument";
    case PL_GORN_CAPACITY_EXCEEDED: return "capacity-exceeded";
    case PL_GORN_DUPLICATE_ID: return "duplicate-id";
    case PL_GORN_NOT_FOUND: return "not-found";
    case PL_GORN_PARSER_UNAVAILABLE: return "parser-unavailable";
    case PL_GORN_PARSE_FAILED: return "parse-failed";
    case PL_GORN_INVALID_IR: return "invalid-ir";
    default: return "unknown";
    }
}
