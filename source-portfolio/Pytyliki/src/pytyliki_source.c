#include "pytyliki_source.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

typedef enum token_kind {
    TOKEN_EOF = 0,
    TOKEN_IDENTIFIER,
    TOKEN_INTEGER,
    TOKEN_STRING,
    TOKEN_PUNCTUATION,
    TOKEN_ARROW
} token_kind;

typedef struct token {
    token_kind kind;
    const char *start;
    size_t length;
    size_t offset;
    uint64_t integer;
    char punctuation;
    uint32_t line;
    uint32_t column;
} token;

typedef struct parser {
    const char *source;
    size_t length;
    size_t position;
    uint32_t line;
    uint32_t column;
    token current;
    pytyliki_source_module_v1 *module;
    pytyliki_source_report_v1 *report;
    pytyliki_source_status_v1 status;
    uint32_t function_index;
} parser;

typedef struct intrinsic_spec {
    const char *name;
    uint32_t id;
    pytyliki_source_type_v1 arguments[PYTYLIKI_SOURCE_MAX_ARGUMENTS];
    uint32_t argument_count;
    pytyliki_source_type_v1 result;
    uint32_t effects;
} intrinsic_spec;

#define INTRINSIC_MEMORY_COPY PYTYLIKI_INTRINSIC_MEMORY_COPY
#define INTRINSIC_MEMORY_FILL PYTYLIKI_INTRINSIC_MEMORY_FILL
#define INTRINSIC_MEMORY_COMPARE PYTYLIKI_INTRINSIC_MEMORY_COMPARE
#define INTRINSIC_MEMORY_SLICE PYTYLIKI_INTRINSIC_MEMORY_SLICE
#define INTRINSIC_BITS_EXTRACT_U64 PYTYLIKI_INTRINSIC_BITS_EXTRACT_U64
#define INTRINSIC_BITS_INSERT_U64 PYTYLIKI_INTRINSIC_BITS_INSERT_U64
#define INTRINSIC_BITS_ROTATE_LEFT_U64 PYTYLIKI_INTRINSIC_BITS_ROTATE_LEFT_U64
#define INTRINSIC_CHECKED_ADD_U64 PYTYLIKI_INTRINSIC_CHECKED_ADD_U64
#define INTRINSIC_CHECKED_SUB_U64 PYTYLIKI_INTRINSIC_CHECKED_SUB_U64
#define INTRINSIC_CHECKED_MUL_U64 PYTYLIKI_INTRINSIC_CHECKED_MUL_U64
#define INTRINSIC_CHECKED_DIV_U64 PYTYLIKI_INTRINSIC_CHECKED_DIV_U64
#define INTRINSIC_STRING_VALIDATE_UTF8 PYTYLIKI_INTRINSIC_STRING_VALIDATE_UTF8
#define INTRINSIC_STRING_BYTE_LENGTH PYTYLIKI_INTRINSIC_STRING_BYTE_LENGTH
#define INTRINSIC_ATOMIC_LOAD_U32 PYTYLIKI_INTRINSIC_ATOMIC_LOAD_U32
#define INTRINSIC_ATOMIC_STORE_U32 PYTYLIKI_INTRINSIC_ATOMIC_STORE_U32
#define INTRINSIC_ATOMIC_FETCH_ADD_U32 PYTYLIKI_INTRINSIC_ATOMIC_FETCH_ADD_U32
#define INTRINSIC_ATOMIC_COMPARE_EXCHANGE_U32 PYTYLIKI_INTRINSIC_ATOMIC_COMPARE_EXCHANGE_U32
#define INTRINSIC_CONCURRENCY_FENCE PYTYLIKI_INTRINSIC_CONCURRENCY_FENCE
#define INTRINSIC_IO_READ PYTYLIKI_INTRINSIC_IO_READ
#define INTRINSIC_IO_WRITE PYTYLIKI_INTRINSIC_IO_WRITE
#define INTRINSIC_IO_FLUSH PYTYLIKI_INTRINSIC_IO_FLUSH
#define INTRINSIC_TELEMETRY_COUNTER PYTYLIKI_INTRINSIC_TELEMETRY_COUNTER
#define INTRINSIC_TELEMETRY_EVENT PYTYLIKI_INTRINSIC_TELEMETRY_EVENT
#define INTRINSIC_COMPTIME_SIZEOF PYTYLIKI_INTRINSIC_COMPTIME_SIZEOF
#define INTRINSIC_COMPTIME_ALIGNOF PYTYLIKI_INTRINSIC_COMPTIME_ALIGNOF
#define INTRINSIC_COMPTIME_REPEAT_U8 PYTYLIKI_INTRINSIC_COMPTIME_REPEAT_U8

#define EFFECT_MEMORY_RW \
    (PYTYLIKI_EFFECT_MEMORY_READ | PYTYLIKI_EFFECT_MEMORY_WRITE)
#define EFFECT_IO_READ \
    (PYTYLIKI_EFFECT_IO_READ | PYTYLIKI_EFFECT_MEMORY_WRITE)
#define EFFECT_IO_WRITE \
    (PYTYLIKI_EFFECT_IO_WRITE | PYTYLIKI_EFFECT_MEMORY_READ)

static const intrinsic_spec intrinsics[] = {
    {"memory.copy", INTRINSIC_MEMORY_COPY,
     {PYTYLIKI_TYPE_MUT_BYTES, PYTYLIKI_TYPE_BYTES, PYTYLIKI_TYPE_USIZE},
     3u, PYTYLIKI_TYPE_RESULT_VOID, EFFECT_MEMORY_RW},
    {"memory.fill", INTRINSIC_MEMORY_FILL,
     {PYTYLIKI_TYPE_MUT_BYTES, PYTYLIKI_TYPE_U8, PYTYLIKI_TYPE_USIZE},
     3u, PYTYLIKI_TYPE_RESULT_VOID, PYTYLIKI_EFFECT_MEMORY_WRITE},
    {"memory.compare", INTRINSIC_MEMORY_COMPARE,
     {PYTYLIKI_TYPE_BYTES, PYTYLIKI_TYPE_BYTES, PYTYLIKI_TYPE_USIZE},
     3u, PYTYLIKI_TYPE_U64, PYTYLIKI_EFFECT_MEMORY_READ},
    {"memory.slice", INTRINSIC_MEMORY_SLICE,
     {PYTYLIKI_TYPE_BYTES, PYTYLIKI_TYPE_USIZE, PYTYLIKI_TYPE_USIZE},
     3u, PYTYLIKI_TYPE_RESULT_BYTES, PYTYLIKI_EFFECT_MEMORY_READ},
    {"bits.extract_u64", INTRINSIC_BITS_EXTRACT_U64,
     {PYTYLIKI_TYPE_U64, PYTYLIKI_TYPE_U32, PYTYLIKI_TYPE_U32},
     3u, PYTYLIKI_TYPE_RESULT_U64, 0u},
    {"bits.insert_u64", INTRINSIC_BITS_INSERT_U64,
     {PYTYLIKI_TYPE_U64, PYTYLIKI_TYPE_U64, PYTYLIKI_TYPE_U32,
      PYTYLIKI_TYPE_U32},
     4u, PYTYLIKI_TYPE_RESULT_U64, 0u},
    {"bits.rotate_left_u64", INTRINSIC_BITS_ROTATE_LEFT_U64,
     {PYTYLIKI_TYPE_U64, PYTYLIKI_TYPE_U32},
     2u, PYTYLIKI_TYPE_U64, 0u},
    {"checked.add_u64", INTRINSIC_CHECKED_ADD_U64,
     {PYTYLIKI_TYPE_U64, PYTYLIKI_TYPE_U64},
     2u, PYTYLIKI_TYPE_RESULT_U64, 0u},
    {"checked.sub_u64", INTRINSIC_CHECKED_SUB_U64,
     {PYTYLIKI_TYPE_U64, PYTYLIKI_TYPE_U64},
     2u, PYTYLIKI_TYPE_RESULT_U64, 0u},
    {"checked.mul_u64", INTRINSIC_CHECKED_MUL_U64,
     {PYTYLIKI_TYPE_U64, PYTYLIKI_TYPE_U64},
     2u, PYTYLIKI_TYPE_RESULT_U64, 0u},
    {"checked.div_u64", INTRINSIC_CHECKED_DIV_U64,
     {PYTYLIKI_TYPE_U64, PYTYLIKI_TYPE_U64},
     2u, PYTYLIKI_TYPE_RESULT_U64, 0u},
    {"string.validate_utf8", INTRINSIC_STRING_VALIDATE_UTF8,
     {PYTYLIKI_TYPE_BYTES}, 1u, PYTYLIKI_TYPE_BOOL,
     PYTYLIKI_EFFECT_MEMORY_READ},
    {"string.byte_length", INTRINSIC_STRING_BYTE_LENGTH,
     {PYTYLIKI_TYPE_STR}, 1u, PYTYLIKI_TYPE_USIZE, 0u},
    {"atomic.load_u32", INTRINSIC_ATOMIC_LOAD_U32,
     {PYTYLIKI_TYPE_ATOMIC_U32, PYTYLIKI_TYPE_MEMORY_ORDER},
     2u, PYTYLIKI_TYPE_U32, PYTYLIKI_EFFECT_CONCURRENCY},
    {"atomic.store_u32", INTRINSIC_ATOMIC_STORE_U32,
     {PYTYLIKI_TYPE_ATOMIC_U32, PYTYLIKI_TYPE_U32,
      PYTYLIKI_TYPE_MEMORY_ORDER},
     3u, PYTYLIKI_TYPE_UNIT, PYTYLIKI_EFFECT_CONCURRENCY},
    {"atomic.fetch_add_u32", INTRINSIC_ATOMIC_FETCH_ADD_U32,
     {PYTYLIKI_TYPE_ATOMIC_U32, PYTYLIKI_TYPE_U32,
      PYTYLIKI_TYPE_MEMORY_ORDER},
     3u, PYTYLIKI_TYPE_U32, PYTYLIKI_EFFECT_CONCURRENCY},
    {"atomic.compare_exchange_u32", INTRINSIC_ATOMIC_COMPARE_EXCHANGE_U32,
     {PYTYLIKI_TYPE_ATOMIC_U32, PYTYLIKI_TYPE_U32, PYTYLIKI_TYPE_U32,
      PYTYLIKI_TYPE_MEMORY_ORDER, PYTYLIKI_TYPE_MEMORY_ORDER},
     5u, PYTYLIKI_TYPE_BOOL, PYTYLIKI_EFFECT_CONCURRENCY},
    {"concurrency.fence", INTRINSIC_CONCURRENCY_FENCE,
     {PYTYLIKI_TYPE_MEMORY_ORDER}, 1u, PYTYLIKI_TYPE_UNIT,
     PYTYLIKI_EFFECT_CONCURRENCY},
    {"io.read", INTRINSIC_IO_READ,
     {PYTYLIKI_TYPE_IO_READER, PYTYLIKI_TYPE_MUT_BYTES},
     2u, PYTYLIKI_TYPE_RESULT_USIZE, EFFECT_IO_READ},
    {"io.write", INTRINSIC_IO_WRITE,
     {PYTYLIKI_TYPE_IO_WRITER, PYTYLIKI_TYPE_BYTES},
     2u, PYTYLIKI_TYPE_RESULT_USIZE, EFFECT_IO_WRITE},
    {"io.flush", INTRINSIC_IO_FLUSH,
     {PYTYLIKI_TYPE_IO_WRITER}, 1u, PYTYLIKI_TYPE_RESULT_VOID,
     PYTYLIKI_EFFECT_IO_WRITE},
    {"telemetry.counter", INTRINSIC_TELEMETRY_COUNTER,
     {PYTYLIKI_TYPE_TELEMETRY_SINK, PYTYLIKI_TYPE_STR, PYTYLIKI_TYPE_U64},
     3u, PYTYLIKI_TYPE_UNIT, PYTYLIKI_EFFECT_TELEMETRY},
    {"telemetry.event", INTRINSIC_TELEMETRY_EVENT,
     {PYTYLIKI_TYPE_TELEMETRY_SINK, PYTYLIKI_TYPE_STR, PYTYLIKI_TYPE_U64},
     3u, PYTYLIKI_TYPE_UNIT, PYTYLIKI_EFFECT_TELEMETRY},
    {"comptime.sizeof", INTRINSIC_COMPTIME_SIZEOF,
     {PYTYLIKI_TYPE_STR}, 1u, PYTYLIKI_TYPE_USIZE,
     PYTYLIKI_EFFECT_COMPTIME},
    {"comptime.alignof", INTRINSIC_COMPTIME_ALIGNOF,
     {PYTYLIKI_TYPE_STR}, 1u, PYTYLIKI_TYPE_USIZE,
     PYTYLIKI_EFFECT_COMPTIME},
    {"comptime.repeat_u8", INTRINSIC_COMPTIME_REPEAT_U8,
     {PYTYLIKI_TYPE_U8, PYTYLIKI_TYPE_USIZE},
     2u, PYTYLIKI_TYPE_CONST_BYTES, PYTYLIKI_EFFECT_COMPTIME}
};

static int is_alpha(char value) {
    return (value >= 'a' && value <= 'z') ||
           (value >= 'A' && value <= 'Z') || value == '_';
}

static int is_digit(char value) {
    return value >= '0' && value <= '9';
}

static int is_hex_digit(char value) {
    return is_digit(value) || (value >= 'a' && value <= 'f') ||
           (value >= 'A' && value <= 'F');
}

static unsigned hex_value(char value) {
    if (value >= '0' && value <= '9') return (unsigned)(value - '0');
    if (value >= 'a' && value <= 'f') return (unsigned)(value - 'a') + 10u;
    return (unsigned)(value - 'A') + 10u;
}

static pytyliki_source_span_v1 token_span(const token *value) {
    pytyliki_source_span_v1 span;
    span.byte_offset = (uint32_t)value->offset;
    span.byte_length = (uint32_t)value->length;
    span.line = value->line;
    span.column = value->column;
    return span;
}

static pytyliki_source_status_v1 parser_fail(
    parser *state, pytyliki_source_status_v1 status, const char *message) {
    if (state->status != PYTYLIKI_SOURCE_OK) return state->status;
    state->status = status;
    state->report->status = (uint32_t)status;
    state->report->line = state->current.line;
    state->report->column = state->current.column;
    state->report->function_index = state->function_index;
    (void)snprintf(state->report->message,
                   sizeof(state->report->message), "%s", message);
    return status;
}

static int lexer_next(parser *state) {
    token next;
    uint64_t number = 0u;
    unsigned base = 10u;
    size_t digits = 0u;

    while (state->position < state->length) {
        char value = state->source[state->position];
        if (value == ' ' || value == '\t' || value == '\r' ||
            value == '\v' || value == '\f') {
            ++state->position;
            ++state->column;
            continue;
        }
        if (value == '\n') {
            ++state->position;
            ++state->line;
            state->column = 1u;
            continue;
        }
        if (value == '#') {
            while (state->position < state->length &&
                   state->source[state->position] != '\n') {
                ++state->position;
                ++state->column;
            }
            continue;
        }
        break;
    }

    memset(&next, 0, sizeof(next));
    next.start = state->source + state->position;
    next.offset = state->position;
    next.line = state->line;
    next.column = state->column;

    if (state->position >= state->length) {
        next.kind = TOKEN_EOF;
        state->current = next;
        return 1;
    }

    if (is_alpha(state->source[state->position])) {
        next.kind = TOKEN_IDENTIFIER;
        while (state->position < state->length) {
            char value = state->source[state->position];
            if (!is_alpha(value) && !is_digit(value)) break;
            ++state->position;
            ++state->column;
            ++next.length;
        }
        state->current = next;
        return 1;
    }

    if (is_digit(state->source[state->position])) {
        next.kind = TOKEN_INTEGER;
        if (state->source[state->position] == '0' &&
            state->position + 1u < state->length &&
            (state->source[state->position + 1u] == 'x' ||
             state->source[state->position + 1u] == 'X')) {
            base = 16u;
            state->position += 2u;
            state->column += 2u;
        }
        while (state->position < state->length) {
            char value = state->source[state->position];
            unsigned digit;
            if (base == 16u) {
                if (!is_hex_digit(value)) break;
                digit = hex_value(value);
            } else {
                if (!is_digit(value)) break;
                digit = (unsigned)(value - '0');
            }
            if (number > (UINT64_MAX - digit) / base) {
                state->current = next;
                return parser_fail(state, PYTYLIKI_SOURCE_LIMIT_EXCEEDED,
                                   "integer literal exceeds u64");
            }
            number = number * base + digit;
            ++digits;
            ++state->position;
            ++state->column;
            ++next.length;
        }
        if (digits == 0u) {
            state->current = next;
            return parser_fail(state, PYTYLIKI_SOURCE_SYNTAX_ERROR,
                               "hexadecimal literal requires digits");
        }
        next.integer = number;
        state->current = next;
        return 1;
    }

    if (state->source[state->position] == '"') {
        next.kind = TOKEN_STRING;
        ++state->position;
        ++state->column;
        next.start = state->source + state->position;
        while (state->position < state->length) {
            char value = state->source[state->position];
            if (value == '"') break;
            if (value == '\n' || value == '\r') {
                state->current = next;
                return parser_fail(state, PYTYLIKI_SOURCE_SYNTAX_ERROR,
                                   "string literal cannot contain a raw newline");
            }
            if (value == '\\') {
                ++state->position;
                ++state->column;
                if (state->position >= state->length) break;
                value = state->source[state->position];
                if (value != '"' && value != '\\' && value != 'n' &&
                    value != 'r' && value != 't') {
                    state->current = next;
                    return parser_fail(state, PYTYLIKI_SOURCE_SYNTAX_ERROR,
                                       "unsupported string escape");
                }
                next.length += 2u;
                ++state->position;
                ++state->column;
                continue;
            }
            ++next.length;
            ++state->position;
            ++state->column;
        }
        if (state->position >= state->length ||
            state->source[state->position] != '"') {
            state->current = next;
            return parser_fail(state, PYTYLIKI_SOURCE_SYNTAX_ERROR,
                               "unterminated string literal");
        }
        ++state->position;
        ++state->column;
        state->current = next;
        return 1;
    }

    if (state->source[state->position] == '-' &&
        state->position + 1u < state->length &&
        state->source[state->position + 1u] == '>') {
        next.kind = TOKEN_ARROW;
        next.length = 2u;
        state->position += 2u;
        state->column += 2u;
        state->current = next;
        return 1;
    }

    next.kind = TOKEN_PUNCTUATION;
    next.punctuation = state->source[state->position];
    next.length = 1u;
    if (strchr("{}(),:;.=", next.punctuation) == NULL) {
        state->current = next;
        return parser_fail(state, PYTYLIKI_SOURCE_SYNTAX_ERROR,
                           "unsupported source character");
    }
    ++state->position;
    ++state->column;
    state->current = next;
    return 1;
}

static int token_is_word(const token *value, const char *word) {
    size_t length = strlen(word);
    return value->kind == TOKEN_IDENTIFIER && value->length == length &&
           memcmp(value->start, word, length) == 0;
}

static int token_is_punctuation(const token *value, char punctuation) {
    return value->kind == TOKEN_PUNCTUATION &&
           value->punctuation == punctuation;
}

static int advance(parser *state) {
    return lexer_next(state);
}

static int expect_word(parser *state, const char *word) {
    if (!token_is_word(&state->current, word)) {
        char message[128];
        (void)snprintf(message, sizeof(message), "expected '%s'", word);
        (void)parser_fail(state, PYTYLIKI_SOURCE_SYNTAX_ERROR, message);
        return 0;
    }
    return advance(state);
}

static int expect_punctuation(parser *state, char punctuation) {
    if (!token_is_punctuation(&state->current, punctuation)) {
        char message[128];
        (void)snprintf(message, sizeof(message), "expected '%c'", punctuation);
        (void)parser_fail(state, PYTYLIKI_SOURCE_SYNTAX_ERROR, message);
        return 0;
    }
    return advance(state);
}

static int copy_token_text(parser *state, char *output, size_t capacity) {
    if (state->current.kind != TOKEN_IDENTIFIER ||
        state->current.length == 0u || state->current.length >= capacity) {
        (void)parser_fail(state,
                          state->current.kind == TOKEN_IDENTIFIER
                              ? PYTYLIKI_SOURCE_LIMIT_EXCEEDED
                              : PYTYLIKI_SOURCE_SYNTAX_ERROR,
                          "identifier is empty or exceeds its fixed capacity");
        return 0;
    }
    memcpy(output, state->current.start, state->current.length);
    output[state->current.length] = '\0';
    return 1;
}

static int parse_qualified_name(parser *state, char *output,
                                size_t capacity) {
    size_t used = 0u;
    for (;;) {
        size_t part_length;
        if (state->current.kind != TOKEN_IDENTIFIER ||
            state->current.length == 0u) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_SYNTAX_ERROR,
                              "expected identifier in qualified name");
            return 0;
        }
        part_length = state->current.length;
        if (part_length >= capacity || used > capacity - part_length - 1u) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_LIMIT_EXCEEDED,
                              "qualified name exceeds its fixed capacity");
            return 0;
        }
        memcpy(output + used, state->current.start, part_length);
        used += part_length;
        if (!advance(state)) return 0;
        if (!token_is_punctuation(&state->current, '.')) break;
        if (used + 1u >= capacity) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_LIMIT_EXCEEDED,
                              "qualified name exceeds its fixed capacity");
            return 0;
        }
        output[used++] = '.';
        if (!advance(state)) return 0;
    }
    output[used] = '\0';
    return 1;
}

static pytyliki_source_type_v1 parse_type_name(const char *name) {
    static const struct {
        const char *name;
        pytyliki_source_type_v1 type;
    } types[] = {
        {"unit", PYTYLIKI_TYPE_UNIT}, {"bool", PYTYLIKI_TYPE_BOOL},
        {"u8", PYTYLIKI_TYPE_U8}, {"u16", PYTYLIKI_TYPE_U16},
        {"u32", PYTYLIKI_TYPE_U32}, {"u64", PYTYLIKI_TYPE_U64},
        {"i8", PYTYLIKI_TYPE_I8}, {"i16", PYTYLIKI_TYPE_I16},
        {"i32", PYTYLIKI_TYPE_I32}, {"i64", PYTYLIKI_TYPE_I64},
        {"usize", PYTYLIKI_TYPE_USIZE}, {"str", PYTYLIKI_TYPE_STR},
        {"bytes", PYTYLIKI_TYPE_BYTES},
        {"mut_bytes", PYTYLIKI_TYPE_MUT_BYTES},
        {"atomic_u32", PYTYLIKI_TYPE_ATOMIC_U32},
        {"io_reader", PYTYLIKI_TYPE_IO_READER},
        {"io_writer", PYTYLIKI_TYPE_IO_WRITER},
        {"telemetry_sink", PYTYLIKI_TYPE_TELEMETRY_SINK},
        {"memory_order", PYTYLIKI_TYPE_MEMORY_ORDER},
        {"result_void", PYTYLIKI_TYPE_RESULT_VOID},
        {"result_u64", PYTYLIKI_TYPE_RESULT_U64},
        {"result_usize", PYTYLIKI_TYPE_RESULT_USIZE},
        {"result_bytes", PYTYLIKI_TYPE_RESULT_BYTES},
        {"const_bytes", PYTYLIKI_TYPE_CONST_BYTES}
    };
    size_t index;
    for (index = 0u; index < sizeof(types) / sizeof(types[0]); ++index) {
        if (strcmp(name, types[index].name) == 0) return types[index].type;
    }
    return PYTYLIKI_TYPE_INVALID;
}

static int parse_type(parser *state, pytyliki_source_type_v1 *type) {
    char name[PYTYLIKI_SOURCE_NAME_CAP];
    if (!copy_token_text(state, name, sizeof(name))) return 0;
    *type = parse_type_name(name);
    if (*type == PYTYLIKI_TYPE_INVALID) {
        (void)parser_fail(state, PYTYLIKI_SOURCE_UNKNOWN_TYPE,
                          "type is not part of Pytyliki Core v1");
        return 0;
    }
    return advance(state);
}

static int parse_effect_name(parser *state, uint32_t *effect) {
    if (token_is_word(&state->current, "memory_read"))
        *effect = PYTYLIKI_EFFECT_MEMORY_READ;
    else if (token_is_word(&state->current, "memory_write"))
        *effect = PYTYLIKI_EFFECT_MEMORY_WRITE;
    else if (token_is_word(&state->current, "concurrency"))
        *effect = PYTYLIKI_EFFECT_CONCURRENCY;
    else if (token_is_word(&state->current, "io_read"))
        *effect = PYTYLIKI_EFFECT_IO_READ;
    else if (token_is_word(&state->current, "io_write"))
        *effect = PYTYLIKI_EFFECT_IO_WRITE;
    else if (token_is_word(&state->current, "telemetry"))
        *effect = PYTYLIKI_EFFECT_TELEMETRY;
    else if (token_is_word(&state->current, "comptime"))
        *effect = PYTYLIKI_EFFECT_COMPTIME;
    else {
        (void)parser_fail(state, PYTYLIKI_SOURCE_SYNTAX_ERROR,
                          "unknown function effect");
        return 0;
    }
    return advance(state);
}

static int parse_effects(parser *state, uint32_t *effects) {
    uint32_t mask = 0u;
    if (!expect_word(state, "effects") ||
        !expect_punctuation(state, '(')) return 0;
    if (token_is_word(&state->current, "pure")) {
        if (!advance(state) || !expect_punctuation(state, ')')) return 0;
        *effects = 0u;
        return 1;
    }
    for (;;) {
        uint32_t effect = 0u;
        if (!parse_effect_name(state, &effect)) return 0;
        if ((mask & effect) != 0u) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_DUPLICATE_NAME,
                              "function effect is declared more than once");
            return 0;
        }
        mask |= effect;
        if (token_is_punctuation(&state->current, ')')) break;
        if (!expect_punctuation(state, ',')) return 0;
    }
    if (!expect_punctuation(state, ')')) return 0;
    *effects = mask;
    return 1;
}

static int copy_identifier(parser *state, char *output, size_t capacity) {
    if (!copy_token_text(state, output, capacity)) return 0;
    return advance(state);
}

static int find_variable(const pytyliki_source_function_v1 *function,
                         const char *name, uint32_t *type) {
    uint32_t index;
    for (index = 0u; index < function->parameter_count; ++index) {
        if (strcmp(function->parameters[index].name, name) == 0) {
            *type = function->parameters[index].type;
            return 1;
        }
    }
    for (index = 0u; index < function->local_count; ++index) {
        if (strcmp(function->locals[index].name, name) == 0) {
            *type = function->locals[index].type;
            return 1;
        }
    }
    return 0;
}

static int add_parameter(parser *state,
                         pytyliki_source_function_v1 *function) {
    pytyliki_source_parameter_v1 *parameter;
    uint32_t ignored_type;
    pytyliki_source_type_v1 parameter_type;
    if (function->parameter_count >= PYTYLIKI_SOURCE_MAX_PARAMETERS) {
        (void)parser_fail(state, PYTYLIKI_SOURCE_LIMIT_EXCEEDED,
                          "function parameter limit exceeded");
        return 0;
    }
    parameter = &function->parameters[function->parameter_count];
    parameter->span = token_span(&state->current);
    if (!copy_identifier(state, parameter->name, sizeof(parameter->name)) ||
        !expect_punctuation(state, ':') ||
        !parse_type(state, &parameter_type)) {
        return 0;
    }
    parameter->type = (uint32_t)parameter_type;
    if (find_variable(function, parameter->name, &ignored_type)) {
        (void)parser_fail(state, PYTYLIKI_SOURCE_DUPLICATE_NAME,
                          "parameter name is already in use");
        return 0;
    }
    ++function->parameter_count;
    return 1;
}

static int memory_order_value(const char *name, uint64_t *value) {
    static const struct {
        const char *name;
        uint64_t value;
    } orders[] = {
        {"relaxed", 0u}, {"consume", 1u}, {"acquire", 2u},
        {"release", 3u}, {"acq_rel", 4u}, {"seq_cst", 5u}
    };
    size_t index;
    for (index = 0u; index < sizeof(orders) / sizeof(orders[0]); ++index) {
        if (strcmp(name, orders[index].name) == 0) {
            *value = orders[index].value;
            return 1;
        }
    }
    return 0;
}

static int parse_value(parser *state,
                       const pytyliki_source_function_v1 *function,
                       pytyliki_source_value_v1 *value) {
    uint32_t variable_type;
    memset(value, 0, sizeof(*value));
    value->span = token_span(&state->current);
    if (state->current.kind == TOKEN_INTEGER) {
        value->kind = PYTYLIKI_VALUE_INTEGER;
        value->integer = state->current.integer;
        return advance(state);
    }
    if (state->current.kind == TOKEN_STRING) {
        if (state->current.length >= sizeof(value->text)) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_LIMIT_EXCEEDED,
                              "string literal exceeds the bounded AST capacity");
            return 0;
        }
        size_t input_index = 0u;
        size_t output_index = 0u;
        value->kind = PYTYLIKI_VALUE_STRING;
        value->type = PYTYLIKI_TYPE_STR;
        while (input_index < state->current.length) {
            char byte = state->current.start[input_index++];
            if (byte == '\\') {
                if (input_index >= state->current.length) {
                    (void)parser_fail(state, PYTYLIKI_SOURCE_SYNTAX_ERROR,
                                      "string escape is incomplete");
                    return 0;
                }
                byte = state->current.start[input_index++];
                switch (byte) {
                    case '"': byte = '"'; break;
                    case '\\': byte = '\\'; break;
                    case 'n': byte = '\n'; break;
                    case 'r': byte = '\r'; break;
                    case 't': byte = '\t'; break;
                    default:
                        (void)parser_fail(state, PYTYLIKI_SOURCE_SYNTAX_ERROR,
                                          "unsupported string escape");
                        return 0;
                }
            }
            value->text[output_index++] = byte;
        }
        value->text[output_index] = '\0';
        return advance(state);
    }
    if (state->current.kind != TOKEN_IDENTIFIER) {
        (void)parser_fail(state, PYTYLIKI_SOURCE_SYNTAX_ERROR,
                          "expected a literal, memory-order value or local name");
        return 0;
    }
    if (token_is_word(&state->current, "true") ||
        token_is_word(&state->current, "false")) {
        value->kind = PYTYLIKI_VALUE_BOOLEAN;
        value->type = PYTYLIKI_TYPE_BOOL;
        value->integer = token_is_word(&state->current, "true") ? 1u : 0u;
        return advance(state);
    }
    {
        char name[PYTYLIKI_SOURCE_NAME_CAP];
        if (!copy_token_text(state, name, sizeof(name))) return 0;
        if (memory_order_value(name, &value->integer)) {
            value->kind = PYTYLIKI_VALUE_MEMORY_ORDER;
            value->type = PYTYLIKI_TYPE_MEMORY_ORDER;
            return advance(state);
        }
        if (!find_variable(function, name, &variable_type)) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_UNKNOWN_SYMBOL,
                              "value name is not a declared parameter or local");
            return 0;
        }
        value->kind = PYTYLIKI_VALUE_VARIABLE;
        value->type = variable_type;
        (void)snprintf(value->text, sizeof(value->text), "%s", name);
        return advance(state);
    }
}

static int parse_call(parser *state,
                      const pytyliki_source_function_v1 *function,
                      pytyliki_source_operation_v1 *operation,
                      uint32_t statement_kind) {
    uint32_t index;
    memset(operation, 0, sizeof(*operation));
    operation->statement_kind = statement_kind;
    operation->span = token_span(&state->current);
    if (!parse_qualified_name(state, operation->callee,
                              sizeof(operation->callee)) ||
        !expect_punctuation(state, '(')) return 0;
    if (!token_is_punctuation(&state->current, ')')) {
        for (;;) {
            if (operation->argument_count >= PYTYLIKI_SOURCE_MAX_ARGUMENTS) {
                (void)parser_fail(state, PYTYLIKI_SOURCE_LIMIT_EXCEEDED,
                                  "intrinsic argument limit exceeded");
                return 0;
            }
            index = operation->argument_count;
            if (!parse_value(state, function, &operation->arguments[index]))
                return 0;
            ++operation->argument_count;
            if (token_is_punctuation(&state->current, ')')) break;
            if (!expect_punctuation(state, ',')) return 0;
        }
    }
    if (!expect_punctuation(state, ')') ||
        !expect_punctuation(state, ';')) return 0;
    return 1;
}

static int add_operation(parser *state,
                         pytyliki_source_function_v1 *function,
                         const pytyliki_source_operation_v1 *operation) {
    if (function->operation_count >= PYTYLIKI_SOURCE_MAX_OPERATIONS) {
        (void)parser_fail(state, PYTYLIKI_SOURCE_LIMIT_EXCEEDED,
                          "function operation limit exceeded");
        return 0;
    }
    function->operations[function->operation_count++] = *operation;
    ++state->module->operation_count;
    return 1;
}

static int parse_statement(parser *state,
                           pytyliki_source_function_v1 *function,
                           int *return_seen) {
    pytyliki_source_operation_v1 operation;
    if (token_is_word(&state->current, "let")) {
        pytyliki_source_parameter_v1 *local;
        pytyliki_source_type_v1 local_type;
        uint32_t ignored_type;
        if (!advance(state)) return 0;
        if (function->local_count >= PYTYLIKI_SOURCE_MAX_LOCALS) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_LIMIT_EXCEEDED,
                              "function local limit exceeded");
            return 0;
        }
        local = &function->locals[function->local_count];
        local->span = token_span(&state->current);
        if (!copy_identifier(state, local->name, sizeof(local->name)) ||
            !expect_punctuation(state, ':') ||
            !parse_type(state, &local_type) ||
            !expect_punctuation(state, '=')) return 0;
        local->type = (uint32_t)local_type;
        if (find_variable(function, local->name, &ignored_type)) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_DUPLICATE_NAME,
                              "local name is already in use");
            return 0;
        }
        if (!parse_call(state, function, &operation,
                        PYTYLIKI_STATEMENT_BIND)) return 0;
        operation.result_type = local->type;
        (void)snprintf(operation.binding_name, sizeof(operation.binding_name),
                       "%s", local->name);
        if (!add_operation(state, function, &operation)) return 0;
        ++function->local_count;
        return 1;
    }

    if (token_is_word(&state->current, "return")) {
        if (*return_seen) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_RETURN_INVALID,
                              "function contains more than one return statement");
            return 0;
        }
        if (!advance(state)) return 0;
        memset(&operation, 0, sizeof(operation));
        operation.span = token_span(&state->current);
        if (token_is_punctuation(&state->current, ';')) {
            operation.statement_kind = PYTYLIKI_STATEMENT_RETURN_UNIT;
            if (!advance(state)) return 0;
        } else if (state->current.kind == TOKEN_IDENTIFIER) {
            char name[PYTYLIKI_SOURCE_NAME_CAP];
            uint32_t value_type;
            if (!copy_token_text(state, name, sizeof(name))) return 0;
            if (find_variable(function, name, &value_type)) {
                operation.statement_kind = PYTYLIKI_STATEMENT_RETURN_VALUE;
                operation.arguments[0].kind = PYTYLIKI_VALUE_VARIABLE;
                operation.arguments[0].type = value_type;
                operation.arguments[0].span = token_span(&state->current);
                (void)snprintf(operation.arguments[0].text,
                               sizeof(operation.arguments[0].text), "%s", name);
                operation.argument_count = 1u;
                if (!advance(state) || !expect_punctuation(state, ';')) return 0;
            } else {
                if (!parse_call(state, function, &operation,
                                PYTYLIKI_STATEMENT_RETURN_CALL)) return 0;
                operation.result_type = function->return_type;
            }
        } else {
            if (!parse_call(state, function, &operation,
                            PYTYLIKI_STATEMENT_RETURN_CALL)) return 0;
            operation.result_type = function->return_type;
        }
        if (!add_operation(state, function, &operation)) return 0;
        *return_seen = 1;
        return 1;
    }

    if (!parse_call(state, function, &operation, PYTYLIKI_STATEMENT_CALL))
        return 0;
    return add_operation(state, function, &operation);
}

static int parse_function(parser *state) {
    pytyliki_source_function_v1 *function;
    int is_comptime = 0;
    int return_seen = 0;
    uint32_t index;
    pytyliki_source_type_v1 return_type;

    if (state->module->function_count >= PYTYLIKI_SOURCE_MAX_FUNCTIONS) {
        (void)parser_fail(state, PYTYLIKI_SOURCE_LIMIT_EXCEEDED,
                          "module function limit exceeded");
        return 0;
    }
    function = &state->module->functions[state->module->function_count];
    memset(function, 0, sizeof(*function));
    function->span = token_span(&state->current);
    if (token_is_word(&state->current, "comptime")) {
        is_comptime = 1;
        if (!advance(state)) return 0;
    }
    if (!expect_word(state, "fn") ||
        !copy_identifier(state, function->name, sizeof(function->name)) ||
        !expect_punctuation(state, '(')) return 0;

    if (!token_is_punctuation(&state->current, ')')) {
        for (;;) {
            if (!add_parameter(state, function)) return 0;
            if (token_is_punctuation(&state->current, ')')) break;
            if (!expect_punctuation(state, ',')) return 0;
        }
    }
    if (!expect_punctuation(state, ')')) return 0;
    if (state->current.kind != TOKEN_ARROW) {
        (void)parser_fail(state, PYTYLIKI_SOURCE_SYNTAX_ERROR,
                          "function requires an explicit return type");
        return 0;
    }
    if (!advance(state) || !parse_type(state, &return_type) ||
        !parse_effects(state, &function->effects) ||
        !expect_punctuation(state, '{')) return 0;
    function->return_type = (uint32_t)return_type;
    function->is_comptime = is_comptime ? 1u : 0u;

    while (!token_is_punctuation(&state->current, '}') &&
           state->current.kind != TOKEN_EOF) {
        if (return_seen) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_RETURN_INVALID,
                              "return must be the final function statement");
            return 0;
        }
        if (!parse_statement(state, function, &return_seen)) return 0;
    }
    if (!expect_punctuation(state, '}')) return 0;
    if (!return_seen) {
        (void)parser_fail(state, PYTYLIKI_SOURCE_RETURN_INVALID,
                          "function must end with an explicit return");
        return 0;
    }
    for (index = 0u; index < state->module->function_count; ++index) {
        if (strcmp(state->module->functions[index].name, function->name) == 0) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_DUPLICATE_NAME,
                              "function name is declared more than once");
            return 0;
        }
    }
    ++state->module->function_count;
    return 1;
}

static const intrinsic_spec *find_intrinsic(const char *name) {
    size_t index;
    for (index = 0u; index < sizeof(intrinsics) / sizeof(intrinsics[0]);
         ++index) {
        if (strcmp(intrinsics[index].name, name) == 0)
            return &intrinsics[index];
    }
    return NULL;
}

static int find_function(const pytyliki_source_module_v1 *module,
                         const char *name, uint32_t *index) {
    uint32_t item;
    for (item = 0u; item < module->function_count; ++item) {
        if (strcmp(module->functions[item].name, name) == 0) {
            *index = item;
            return 1;
        }
    }
    return 0;
}

static int integer_fits_type(uint64_t value,
                             pytyliki_source_type_v1 type) {
    switch (type) {
        case PYTYLIKI_TYPE_U8: return value <= UINT8_MAX;
        case PYTYLIKI_TYPE_U16: return value <= UINT16_MAX;
        case PYTYLIKI_TYPE_U32: return value <= UINT32_MAX;
        case PYTYLIKI_TYPE_U64:
        case PYTYLIKI_TYPE_USIZE: return 1;
        default: return 0;
    }
}

static int value_matches_type(const pytyliki_source_value_v1 *value,
                              pytyliki_source_type_v1 expected) {
    if (value->kind == PYTYLIKI_VALUE_INTEGER)
        return integer_fits_type(value->integer, expected);
    return value->type == (uint32_t)expected;
}

static int source_layout(const char *name, uint64_t *size,
                         uint64_t *alignment) {
    pytyliki_source_type_v1 type = parse_type_name(name);
    switch (type) {
        case PYTYLIKI_TYPE_UNIT: *size = 0u; *alignment = 1u; return 1;
        case PYTYLIKI_TYPE_BOOL:
        case PYTYLIKI_TYPE_U8:
        case PYTYLIKI_TYPE_I8: *size = 1u; *alignment = 1u; return 1;
        case PYTYLIKI_TYPE_U16:
        case PYTYLIKI_TYPE_I16: *size = 2u; *alignment = 2u; return 1;
        case PYTYLIKI_TYPE_U32:
        case PYTYLIKI_TYPE_I32:
        case PYTYLIKI_TYPE_ATOMIC_U32:
        case PYTYLIKI_TYPE_MEMORY_ORDER: *size = 4u; *alignment = 4u; return 1;
        case PYTYLIKI_TYPE_U64:
        case PYTYLIKI_TYPE_I64:
        case PYTYLIKI_TYPE_USIZE:
        case PYTYLIKI_TYPE_IO_READER:
        case PYTYLIKI_TYPE_IO_WRITER:
        case PYTYLIKI_TYPE_TELEMETRY_SINK: *size = 8u; *alignment = 8u; return 1;
        case PYTYLIKI_TYPE_STR:
        case PYTYLIKI_TYPE_BYTES:
        case PYTYLIKI_TYPE_MUT_BYTES:
        case PYTYLIKI_TYPE_CONST_BYTES: *size = 16u; *alignment = 8u; return 1;
        default: return 0;
    }
}

static int memory_order_is_valid(uint64_t order) {
    return order <= 5u;
}

static int validate_atomic_order(parser *state,
                                 const intrinsic_spec *intrinsic,
                                 const pytyliki_source_operation_v1 *operation) {
    uint64_t success_order;
    uint64_t failure_order;
    if (intrinsic->id == INTRINSIC_ATOMIC_LOAD_U32) {
        uint64_t order;
        if (operation->arguments[1].kind != PYTYLIKI_VALUE_MEMORY_ORDER) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID,
                              "atomic load requires a compile-time memory-order value in v1");
            return 0;
        }
        order = operation->arguments[1].integer;
        if (!memory_order_is_valid(order) || order == 3u || order == 4u) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID,
                              "atomic load requires relaxed, consume, acquire or seq_cst");
            return 0;
        }
    } else if (intrinsic->id == INTRINSIC_ATOMIC_STORE_U32) {
        uint64_t order;
        if (operation->arguments[2].kind != PYTYLIKI_VALUE_MEMORY_ORDER) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID,
                              "atomic store requires a compile-time memory-order value in v1");
            return 0;
        }
        order = operation->arguments[2].integer;
        if (!memory_order_is_valid(order) || order == 1u || order == 2u ||
            order == 4u) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID,
                              "atomic store requires relaxed, release or seq_cst");
            return 0;
        }
    } else if (intrinsic->id == INTRINSIC_ATOMIC_FETCH_ADD_U32) {
        uint64_t order;
        if (operation->arguments[2].kind != PYTYLIKI_VALUE_MEMORY_ORDER) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID,
                              "atomic fetch_add requires a compile-time memory-order value in v1");
            return 0;
        }
        order = operation->arguments[2].integer;
        if (!memory_order_is_valid(order)) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID,
                              "atomic fetch_add memory order is invalid");
            return 0;
        }
    } else if (intrinsic->id == INTRINSIC_ATOMIC_COMPARE_EXCHANGE_U32) {
        if (operation->arguments[3].kind != PYTYLIKI_VALUE_MEMORY_ORDER ||
            operation->arguments[4].kind != PYTYLIKI_VALUE_MEMORY_ORDER) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID,
                              "compare_exchange requires compile-time memory-order values in v1");
            return 0;
        }
        success_order = operation->arguments[3].integer;
        failure_order = operation->arguments[4].integer;
        if (!memory_order_is_valid(success_order) ||
            !memory_order_is_valid(failure_order) || failure_order == 3u ||
            failure_order == 4u ||
            (success_order == 0u && failure_order != 0u) ||
            (success_order == 1u && failure_order > 1u) ||
            (success_order == 2u && failure_order > 2u) ||
            (success_order == 3u && failure_order != 0u) ||
            (success_order == 4u && failure_order > 2u)) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID,
                              "compare_exchange failure order is invalid or stronger than success order");
            return 0;
        }
    } else if (intrinsic->id == INTRINSIC_CONCURRENCY_FENCE) {
        uint64_t order;
        if (operation->arguments[0].kind != PYTYLIKI_VALUE_MEMORY_ORDER) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID,
                              "concurrency fence requires a compile-time memory-order value in v1");
            return 0;
        }
        order = operation->arguments[0].integer;
        if (order < 2u || order > 5u) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_MEMORY_ORDER_INVALID,
                              "concurrency fence requires acquire, release, acq_rel or seq_cst");
            return 0;
        }
    }
    return 1;
}

static int generate_comptime_value(parser *state,
                                   pytyliki_source_operation_v1 *operation) {
    uint64_t size;
    uint64_t alignment;
    if (operation->intrinsic_id == INTRINSIC_COMPTIME_SIZEOF ||
        operation->intrinsic_id == INTRINSIC_COMPTIME_ALIGNOF) {
        if (operation->argument_count != 1u ||
            operation->arguments[0].kind != PYTYLIKI_VALUE_STRING ||
            !source_layout(operation->arguments[0].text, &size, &alignment)) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_COMPTIME_REJECTED,
                              "comptime layout query requires a supported scalar or view type name");
            return 0;
        }
        operation->constant_valid = 1u;
        operation->constant_value =
            operation->intrinsic_id == INTRINSIC_COMPTIME_SIZEOF
                ? size : alignment;
        return 1;
    }
    if (operation->intrinsic_id == INTRINSIC_COMPTIME_REPEAT_U8) {
        uint64_t byte_value = operation->arguments[0].integer;
        uint64_t count = operation->arguments[1].integer;
        uint64_t index;
        if (operation->arguments[0].kind != PYTYLIKI_VALUE_INTEGER ||
            operation->arguments[1].kind != PYTYLIKI_VALUE_INTEGER ||
            byte_value > UINT8_MAX ||
            count > PYTYLIKI_SOURCE_MAX_GENERATED_BYTES) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_COMPTIME_REJECTED,
                              "comptime.repeat_u8 requires literal values and a count within the fixed output limit");
            return 0;
        }
        operation->generated_length = (uint32_t)count;
        for (index = 0u; index < count; ++index)
            operation->generated_bytes[index] = (uint8_t)byte_value;
        operation->constant_valid = 1u;
        operation->constant_value = count;
        return 1;
    }
    return 1;
}

static int validate_bit_range(parser *state,
                              const intrinsic_spec *intrinsic,
                              const pytyliki_source_operation_v1 *operation) {
    uint32_t offset_index;
    uint32_t width_index;
    uint64_t offset;
    uint64_t width;
    if (intrinsic->id == INTRINSIC_BITS_EXTRACT_U64) {
        offset_index = 1u;
        width_index = 2u;
    } else if (intrinsic->id == INTRINSIC_BITS_INSERT_U64) {
        offset_index = 2u;
        width_index = 3u;
    } else {
        return 1;
    }
    if (operation->arguments[offset_index].kind != PYTYLIKI_VALUE_INTEGER ||
        operation->arguments[width_index].kind != PYTYLIKI_VALUE_INTEGER) {
        return 1;
    }
    offset = operation->arguments[offset_index].integer;
    width = operation->arguments[width_index].integer;
    if (width == 0u || width > 64u || offset >= 64u || width > 64u - offset) {
        (void)parser_fail(state, PYTYLIKI_SOURCE_TYPE_MISMATCH,
                          "constant bit range must satisfy width 1..64 and offset + width <= 64");
        return 0;
    }
    return 1;
}

static int validate_operation(parser *state,
                              pytyliki_source_function_v1 *function,
                              pytyliki_source_operation_v1 *operation) {
    const intrinsic_spec *intrinsic = find_intrinsic(operation->callee);
    uint32_t callee_index = 0u;
    uint32_t index;
    uint32_t result_type;
    uint32_t required_effects;

    if (intrinsic == NULL) {
        pytyliki_source_function_v1 *callee;
        if (find_function(state->module, operation->callee, &callee_index)) {
            callee = &state->module->functions[callee_index];
            if (function->is_comptime != 0u) {
                (void)parser_fail(state, PYTYLIKI_SOURCE_COMPTIME_REJECTED,
                                  "comptime v1 functions may call only compiler intrinsics");
                return 0;
            }
            if (callee->is_comptime != 0u) {
                (void)parser_fail(state, PYTYLIKI_SOURCE_COMPTIME_REJECTED,
                                  "runtime functions cannot call compile-time functions");
                return 0;
            }
            if (operation->argument_count != callee->parameter_count) {
                (void)parser_fail(state, PYTYLIKI_SOURCE_TYPE_MISMATCH,
                                  "function call argument count does not match its declaration");
                return 0;
            }
            for (index = 0u; index < operation->argument_count; ++index) {
                if (!value_matches_type(&operation->arguments[index],
                        (pytyliki_source_type_v1)callee->parameters[index].type)) {
                    (void)parser_fail(state, PYTYLIKI_SOURCE_TYPE_MISMATCH,
                                      "function call argument type does not match its parameter");
                    return 0;
                }
            }
            required_effects = callee->effects;
            result_type = callee->return_type;
        } else {
            (void)parser_fail(state, PYTYLIKI_SOURCE_UNKNOWN_INTRINSIC,
                              "call target is neither a declared function nor a v1 intrinsic");
            return 0;
        }
    } else {
        operation->intrinsic_id = intrinsic->id;
        if (function->is_comptime != 0u &&
            intrinsic->effects != PYTYLIKI_EFFECT_COMPTIME) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_COMPTIME_REJECTED,
                              "comptime v1 functions may use only compile-time intrinsics");
            return 0;
        }
        if (operation->argument_count != intrinsic->argument_count) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_TYPE_MISMATCH,
                              "intrinsic argument count does not match its signature");
            return 0;
        }
        for (index = 0u; index < operation->argument_count; ++index) {
            if (!value_matches_type(&operation->arguments[index],
                    intrinsic->arguments[index])) {
                (void)parser_fail(state, PYTYLIKI_SOURCE_TYPE_MISMATCH,
                                  "intrinsic argument type does not match its signature");
                return 0;
            }
        }
        if (!validate_bit_range(state, intrinsic, operation)) return 0;
        required_effects = intrinsic->effects;
        result_type = (uint32_t)intrinsic->result;
        if (((intrinsic->id >= INTRINSIC_ATOMIC_LOAD_U32 &&
              intrinsic->id <= INTRINSIC_ATOMIC_COMPARE_EXCHANGE_U32) ||
             intrinsic->id == INTRINSIC_CONCURRENCY_FENCE) &&
            !validate_atomic_order(state, intrinsic, operation)) return 0;
        if (intrinsic->id == INTRINSIC_COMPTIME_SIZEOF ||
            intrinsic->id == INTRINSIC_COMPTIME_ALIGNOF ||
            intrinsic->id == INTRINSIC_COMPTIME_REPEAT_U8) {
            if (!function->is_comptime ||
                !generate_comptime_value(state, operation)) {
                if (state->status == PYTYLIKI_SOURCE_OK) {
                    (void)parser_fail(state, PYTYLIKI_SOURCE_COMPTIME_REJECTED,
                                      "compile-time intrinsic used outside a comptime function");
                }
                return 0;
            }
        }
    }

    if ((function->effects & required_effects) != required_effects) {
        (void)parser_fail(state, PYTYLIKI_SOURCE_EFFECT_MISSING,
                          "function effect declaration omits an effect used by its body");
        return 0;
    }
    if (operation->statement_kind == PYTYLIKI_STATEMENT_BIND ||
        operation->statement_kind == PYTYLIKI_STATEMENT_RETURN_CALL) {
        if (operation->result_type != result_type) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_TYPE_MISMATCH,
                              "call result type does not match its binding or function return type");
            return 0;
        }
    } else if (operation->statement_kind == PYTYLIKI_STATEMENT_CALL &&
               result_type != PYTYLIKI_TYPE_UNIT) {
        (void)parser_fail(state, PYTYLIKI_SOURCE_TYPE_MISMATCH,
                          "non-unit call result must be bound or returned");
        return 0;
    }
    return 1;
}

static int visit_call_graph(parser *state, uint32_t index,
                            uint8_t *marks) {
    pytyliki_source_function_v1 *function =
        &state->module->functions[index];
    uint32_t operation_index;
    state->function_index = index;
    state->current.line = function->span.line;
    state->current.column = function->span.column;
    if (marks[index] == 1u) {
        (void)parser_fail(state, PYTYLIKI_SOURCE_RECURSION_REJECTED,
                          "recursive function call graph is not supported in v1");
        return 0;
    }
    if (marks[index] == 2u) return 1;
    marks[index] = 1u;
    for (operation_index = 0u; operation_index < function->operation_count;
         ++operation_index) {
        uint32_t callee_index;
        const pytyliki_source_operation_v1 *operation =
            &function->operations[operation_index];
        if (find_function(state->module, operation->callee, &callee_index) &&
            !visit_call_graph(state, callee_index, marks)) return 0;
    }
    marks[index] = 2u;
    return 1;
}

static int validate_module(parser *state) {
    uint32_t function_index;
    uint8_t marks[PYTYLIKI_SOURCE_MAX_FUNCTIONS] = {0u};
    for (function_index = 0u;
         function_index < state->module->function_count; ++function_index) {
        pytyliki_source_function_v1 *function =
            &state->module->functions[function_index];
        uint32_t operation_index;
        state->function_index = function_index;
        state->current.line = function->span.line;
        state->current.column = function->span.column;
        if (function->is_comptime != 0u) {
            if (function->effects != PYTYLIKI_EFFECT_COMPTIME) {
                (void)parser_fail(state, PYTYLIKI_SOURCE_COMPTIME_REJECTED,
                                  "comptime function must declare only effects(comptime)");
                return 0;
            }
            if (function->return_type != PYTYLIKI_TYPE_USIZE &&
                function->return_type != PYTYLIKI_TYPE_CONST_BYTES) {
                (void)parser_fail(state, PYTYLIKI_SOURCE_COMPTIME_REJECTED,
                                  "comptime v1 functions may return only usize or const_bytes");
                return 0;
            }
        } else if ((function->effects & PYTYLIKI_EFFECT_COMPTIME) != 0u) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_COMPTIME_REJECTED,
                              "runtime function cannot declare the comptime effect");
            return 0;
        }
        for (operation_index = 0u;
             operation_index < function->operation_count; ++operation_index) {
            pytyliki_source_operation_v1 *operation =
                &function->operations[operation_index];
            state->report->operation_index = operation_index;
            state->current.line = operation->span.line;
            state->current.column = operation->span.column;
            if (operation->statement_kind == PYTYLIKI_STATEMENT_CALL ||
                operation->statement_kind == PYTYLIKI_STATEMENT_BIND ||
                operation->statement_kind == PYTYLIKI_STATEMENT_RETURN_CALL) {
                if (!validate_operation(state, function, operation)) return 0;
            } else if (operation->statement_kind ==
                       PYTYLIKI_STATEMENT_RETURN_VALUE) {
                if (operation->arguments[0].type != function->return_type) {
                    (void)parser_fail(state, PYTYLIKI_SOURCE_RETURN_INVALID,
                                      "returned value type differs from the function return type");
                    return 0;
                }
            } else if (operation->statement_kind ==
                       PYTYLIKI_STATEMENT_RETURN_UNIT) {
                if (function->return_type != PYTYLIKI_TYPE_UNIT) {
                    (void)parser_fail(state, PYTYLIKI_SOURCE_RETURN_INVALID,
                                      "value-returning function cannot use return without a value");
                    return 0;
                }
            }
        }
    }
    for (function_index = 0u;
         function_index < state->module->function_count; ++function_index) {
        if (!visit_call_graph(state, function_index, marks)) return 0;
    }
    return 1;
}

static int parse_module(parser *state) {
    if (!expect_word(state, "module") ||
        !parse_qualified_name(state, state->module->module_name,
                              sizeof(state->module->module_name)) ||
        !expect_punctuation(state, ';') ||
        !expect_word(state, "target")) return 0;
    if (!token_is_word(&state->current, "x86_64")) {
        (void)parser_fail(state, PYTYLIKI_SOURCE_SYNTAX_ERROR,
                          "Pytyliki Core v1 currently requires target x86_64");
        return 0;
    }
    (void)snprintf(state->module->target, sizeof(state->module->target),
                   "x86_64");
    if (!advance(state) || !expect_punctuation(state, ';')) return 0;
    while (state->current.kind != TOKEN_EOF) {
        if (!token_is_word(&state->current, "fn") &&
            !token_is_word(&state->current, "comptime")) {
            (void)parser_fail(state, PYTYLIKI_SOURCE_SYNTAX_ERROR,
                              "only source-level function declarations are allowed at module scope");
            return 0;
        }
        if (!parse_function(state)) return 0;
    }
    if (state->module->function_count == 0u) {
        (void)parser_fail(state, PYTYLIKI_SOURCE_SYNTAX_ERROR,
                          "module must define at least one function");
        return 0;
    }
    return validate_module(state);
}

pytyliki_source_status_v1 pytyliki_source_parse_v1(
    const char *source, size_t source_length,
    pytyliki_source_module_v1 *module,
    pytyliki_source_report_v1 *report) {
    parser state;
    if (module == NULL || report == NULL)
        return PYTYLIKI_SOURCE_INVALID_ARGUMENT;
    memset(module, 0, sizeof(*module));
    memset(report, 0, sizeof(*report));
    module->struct_size = (uint32_t)sizeof(*module);
    module->abi_version = PYTYLIKI_SOURCE_ABI_V1;
    report->struct_size = (uint32_t)sizeof(*report);
    if (source == NULL || source_length == 0u) {
        report->status = PYTYLIKI_SOURCE_INVALID_ARGUMENT;
        (void)snprintf(report->message, sizeof(report->message),
                       "source and non-zero source length are required");
        return PYTYLIKI_SOURCE_INVALID_ARGUMENT;
    }
    if (source_length > PYTYLIKI_SOURCE_MAX_BYTES ||
        source_length > UINT32_MAX) {
        report->status = PYTYLIKI_SOURCE_LIMIT_EXCEEDED;
        (void)snprintf(report->message, sizeof(report->message),
                       "source exceeds the 64 KiB translation-unit limit");
        return PYTYLIKI_SOURCE_LIMIT_EXCEEDED;
    }
    memset(&state, 0, sizeof(state));
    state.source = source;
    state.length = source_length;
    state.line = 1u;
    state.column = 1u;
    state.module = module;
    state.report = report;
    state.status = PYTYLIKI_SOURCE_OK;
    if (!advance(&state) || !parse_module(&state)) {
        if (state.status == PYTYLIKI_SOURCE_OK) {
            (void)parser_fail(&state, PYTYLIKI_SOURCE_SYNTAX_ERROR,
                              "source parse failed");
        }
        return state.status;
    }
    report->status = PYTYLIKI_SOURCE_OK;
    report->function_index = 0u;
    report->operation_index = 0u;
    return PYTYLIKI_SOURCE_OK;
}

const char *pytyliki_source_status_code_v1(pytyliki_source_status_v1 status) {
    static const char *const codes[] = {
        "PYT-SRC-0000", "PYT-SRC-E0001", "PYT-SRC-E0002",
        "PYT-SRC-E0003", "PYT-SRC-E0004", "PYT-SRC-E0005",
        "PYT-SRC-E0006", "PYT-SRC-E0007", "PYT-SRC-E0008",
        "PYT-SRC-E0009", "PYT-SRC-E0010", "PYT-SRC-E0011",
        "PYT-SRC-E0012", "PYT-SRC-E0013"
    };
    return (unsigned)status < sizeof(codes) / sizeof(codes[0])
        ? codes[(unsigned)status] : "PYT-SRC-UNKNOWN";
}

const char *pytyliki_source_type_name_v1(pytyliki_source_type_v1 type) {
    static const char *const names[] = {
        "invalid", "unit", "bool", "u8", "u16", "u32", "u64",
        "i8", "i16", "i32", "i64", "usize", "str", "bytes",
        "mut_bytes", "atomic_u32", "io_reader", "io_writer",
        "telemetry_sink", "memory_order", "result_void", "result_u64",
        "result_usize", "result_bytes", "const_bytes"
    };
    return (unsigned)type < sizeof(names) / sizeof(names[0])
        ? names[(unsigned)type] : "unknown";
}
