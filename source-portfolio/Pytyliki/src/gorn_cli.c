#include "gorn.h"

#include <stdio.h>
#include <string.h>

static void usage(FILE *stream) {
    fprintf(stream,
        "Pytyliki GORN 0.1.0 — Global Oriental Real-Mathematics kNowledge\n"
        "Usage:\n"
        "  pytyliki-gorn profiles\n"
        "  pytyliki-gorn show DIALECT_ID\n"
        "  pytyliki-gorn self-check\n"
        "Built-in entries are language profiles; parser adapters are registered explicitly.\n");
}

static void print_profiles(const pl_gorn_registry *registry) {
    size_t i;
    puts("GORN heterogeneous language profiles");
    puts("ID                         | DOMAIN                 | PARADIGM             | MATURITY       | PARSER");
    puts("---------------------------+------------------------+----------------------+----------------+--------");
    for (i = 0u; i < pl_gorn_registry_count(registry); ++i) {
        const pl_gorn_dialect *dialect = pl_gorn_registry_at(registry, i);
        printf("%-26s | %-22s | %-20s | %-14s | %s\n",
               dialect->id, dialect->domain, dialect->paradigm,
               pl_gorn_maturity_name(dialect->maturity),
               pl_gorn_registry_has_parser(registry, dialect->id) ? "registered" : "not yet");
    }
    puts("Profile inventory is not evidence that a grammar, symbolic engine or proof kernel is implemented.");
}

static int print_dialect(const pl_gorn_registry *registry, const char *id) {
    const pl_gorn_dialect *dialect = pl_gorn_registry_find(registry, id);
    if (dialect == NULL) {
        fprintf(stderr, "Unknown GORN dialect: %s\n", id);
        return 2;
    }
    printf("ID:               %s\n", dialect->id);
    printf("Name:             %s\n", dialect->name);
    printf("Domain:           %s\n", dialect->domain);
    printf("Paradigm:         %s\n", dialect->paradigm);
    printf("Notation:         %s\n", dialect->notation);
    printf("Grammar profile:  %s\n", dialect->grammar_profile);
    printf("Semantic profile: %s\n", dialect->semantic_profile);
    printf("Maturity:         %s\n", pl_gorn_maturity_name(dialect->maturity));
    printf("Parser adapter:   %s\n",
           pl_gorn_registry_has_parser(registry, dialect->id) ? "registered" : "not yet implemented");
    return 0;
}

int main(int argc, char **argv) {
    pl_gorn_registry registry;
    if (pl_gorn_registry_init(&registry) != PL_GORN_OK) {
        fputs("pytyliki-gorn: could not initialize dialect registry\n", stderr);
        return 1;
    }
    if (argc == 2 && strcmp(argv[1], "profiles") == 0) {
        print_profiles(&registry);
        return 0;
    }
    if (argc == 3 && strcmp(argv[1], "show") == 0)
        return print_dialect(&registry, argv[2]);
    if (argc == 2 && strcmp(argv[1], "self-check") == 0) {
        const pl_gorn_dialect *nij = pl_gorn_registry_find(&registry, "math.nijenhuis");
        if (nij == NULL || pl_gorn_registry_count(&registry) == 0u) {
            fputs("GORN registry self-check failed\n", stderr);
            return 1;
        }
        printf("GORN registry self-check passed: %zu heterogeneous profiles; "
               "Nijenhuis profile is catalogued; mathematical parser implementation remains separate.\n",
               pl_gorn_registry_count(&registry));
        return 0;
    }
    usage(stderr);
    return 2;
}
