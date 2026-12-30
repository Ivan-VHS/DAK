#define _POSIX_C_SOURCE 200809L

#include "platform_adapters.h"

#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void make_path(char *output, size_t capacity,
                      const char *base, const char *suffix) {
    int written = snprintf(output, capacity, "%s/%s", base, suffix);
    assert(written > 0);
    assert((size_t)written < capacity);
}

static void create_directory(const char *path) {
    assert(mkdir(path, 0700) == 0 || errno == EEXIST);
}

static void write_counter(const char *path, const char *value) {
    FILE *file = fopen(path, "wb");
    assert(file != NULL);
    assert(fputs(value, file) >= 0);
    assert(fclose(file) == 0);
}

int main(void) {
    char root_template[] = "/tmp/pytyliki-rust-edac-XXXXXX";
    char *root = mkdtemp(root_template);
    char mc[1024];
    char mc0[1024];
    char dimm0[1024];
    char ce[1024];
    char ue[1024];
    char dimm_ce[1024];
    pl_tr_evidence_ledger ledger;
    size_t events_added = 0u;
    size_t index;
    int saw_ce = 0;
    int saw_ue = 0;
    int saw_dimm_ce = 0;

    assert(root != NULL);
    make_path(mc, sizeof mc, root, "mc");
    create_directory(mc);
    make_path(mc0, sizeof mc0, mc, "mc0");
    create_directory(mc0);
    make_path(dimm0, sizeof dimm0, mc0, "dimm0");
    create_directory(dimm0);

    make_path(ce, sizeof ce, mc0, "ce_count");
    make_path(ue, sizeof ue, mc0, "ue_count");
    make_path(dimm_ce, sizeof dimm_ce, dimm0, "dimm_ce_count");
    write_counter(ce, "7\n");
    write_counter(ue, "2\n");
    write_counter(dimm_ce, "3\n");

    pl_tr_evidence_init(&ledger);
    assert(pl_tr_linux_edac_collect(root, &ledger, &events_added) == 0);
    assert(events_added == 3u);
    assert(ledger.count == 3u);
    assert(pl_tr_evidence_verify(&ledger) == PL_TR_EVIDENCE_OK);

    for (index = 0u; index < ledger.count; ++index) {
        const pl_tr_platform_event *event = &ledger.entries[index].event;
        assert(event->provider == PL_TR_PROVIDER_LINUX_EDAC);
        assert(event->timestamp_epoch_ns != 0u);
        assert(event->cpu_id == PL_TR_UNKNOWN_CPU);
        if (strcmp(event->source_identity, "mc/mc0/ce_count") == 0) {
            assert(event->counter_total == 7u);
            saw_ce = 1;
        } else if (strcmp(event->source_identity, "mc/mc0/ue_count") == 0) {
            assert(event->counter_total == 2u);
            saw_ue = 1;
        } else if (strcmp(event->source_identity, "mc/mc0/dimm0/dimm_ce_count") == 0) {
            assert(event->counter_total == 3u);
            saw_dimm_ce = 1;
        } else {
            assert(0 && "unexpected EDAC source identity");
        }
    }

    assert(saw_ce && saw_ue && saw_dimm_ce);

    assert(unlink(ce) == 0);
    assert(unlink(ue) == 0);
    assert(unlink(dimm_ce) == 0);
    assert(rmdir(dimm0) == 0);
    assert(rmdir(mc0) == 0);
    assert(rmdir(mc) == 0);
    assert(rmdir(root) == 0);
    return 0;
}
