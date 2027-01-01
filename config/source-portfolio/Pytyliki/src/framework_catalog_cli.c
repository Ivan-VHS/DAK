#include "framework_catalog.h"

#include <stdio.h>
#include <string.h>

static void print_framework(const pl_framework_descriptor *item) {
    printf("%-38s  %-12s  %-10s  %s\n",
           item->id, pl_framework_status_name(item->status),
           item->domain, item->name);
}

static void print_usage(const char *program) {
    printf("Usage: %s [--json | --show FRAMEWORK_ID | --help]\n", program);
    puts("List the bounded Pytyliki framework catalogue by default.");
}

int main(int argc, char **argv) {
    size_t index;

    if (!pl_framework_catalog_validate()) {
        fputs("framework catalogue validation failed\n", stderr);
        return 2;
    }

    if (argc == 2 && strcmp(argv[1], "--help") == 0) {
        print_usage(argv[0]);
        return 0;
    }

    if (argc == 2 && strcmp(argv[1], "--json") == 0) {
        return pl_framework_catalog_write_json(stdout) ? 0 : 2;
    }

    if (argc == 3 && strcmp(argv[1], "--show") == 0) {
        const pl_framework_descriptor *item =
            pl_framework_catalog_find(argv[2]);
        if (item == NULL) {
            fprintf(stderr, "unknown framework: %s\n", argv[2]);
            return 1;
        }
        printf("id: %s\nname: %s\ndomain: %s\nstatus: %s\n",
               item->id, item->name, item->domain,
               pl_framework_status_name(item->status));
        printf("summary: %s\nevidence: %s\nrequires: %s\n",
               item->summary, item->evidence, item->dependencies);
        return 0;
    }

    if (argc != 1) {
        print_usage(argv[0]);
        return 1;
    }

    printf("Pytyliki framework catalogue v%u (%zu/%u)\n",
           PL_FRAMEWORK_CATALOG_VERSION, pl_framework_catalog_count(),
           PL_FRAMEWORK_CATALOG_LIMIT);
    puts("ID                                    STATUS        DOMAIN      NAME");
    for (index = 0u; index < pl_framework_catalog_count(); ++index) {
        print_framework(pl_framework_catalog_at(index));
    }
    return 0;
}
