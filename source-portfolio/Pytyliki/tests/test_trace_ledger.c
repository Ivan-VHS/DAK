#include "trace_ledger.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <string.h>

static pl_trace_record record(const char *digest, double value) {
    pl_trace_record item;
    memset(&item, 0, sizeof item);
    (void)memcpy(item.metric_key, "cpu.package-power", sizeof("cpu.package-power"));
    (void)memcpy(item.unit, "watt", sizeof("watt"));
    (void)memcpy(item.context_key, "profile:idle", sizeof("profile:idle"));
    (void)memcpy(item.source_sha256, digest, PL_TRACE_SHA256_BUFFER_SIZE);
    item.value = value;
    item.absolute_uncertainty = 0.5;
    item.window_start_epoch = 1794000000u;
    item.window_end_epoch = 1794000060u;
    item.sample_count = 60u;
    item.quality = PL_TRACE_OBSERVED;
    return item;
}

int main(void) {
    pl_trace_ledger_entry storage[2];
    pl_trace_ledger ledger;
    pl_trace_ledger_entry readback;
    pl_trace_record first = record("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", 12.0);
    pl_trace_record second = record("bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb", 14.0);
    pl_trace_comparison comparison;
    uint64_t sequence = 0u;

    assert(pl_trace_ledger_init(&ledger, storage, 2u) == PL_TRACE_LEDGER_OK);
    assert(pl_trace_ledger_append(&ledger, &first, &sequence) == PL_TRACE_LEDGER_OK);
    assert(sequence == 1u);
    assert(pl_trace_ledger_append(&ledger, &first, &sequence) == PL_TRACE_LEDGER_DUPLICATE);
    assert(sequence == 0u && ledger.length == 1u);
    first.value = 13.0;
    assert(pl_trace_ledger_append(&ledger, &first, NULL) == PL_TRACE_LEDGER_CONFLICT);
    assert(pl_trace_ledger_append(&ledger, &second, &sequence) == PL_TRACE_LEDGER_OK);
    assert(sequence == 2u && ledger.length == 2u);
    assert(pl_trace_ledger_compare_latest(&ledger, "cpu.package-power", "profile:idle", &comparison) == 1);
    assert(comparison.delta == 2.0);
    assert(pl_trace_ledger_read(&ledger, 1u, &readback) == PL_TRACE_LEDGER_OK);
    assert(readback.sequence == 2u && readback.measurement.value == 14.0);
    assert(pl_trace_ledger_read(&ledger, 2u, &readback) == PL_TRACE_LEDGER_NOT_FOUND);
    assert(pl_trace_ledger_compare_latest(&ledger, "memory.bandwidth", "profile:idle", &comparison) == 0);

    second.value = 15.0;
    assert(pl_trace_ledger_append(&ledger, &second, NULL) == PL_TRACE_LEDGER_CONFLICT);
    second.source_sha256[0] = 'z';
    assert(pl_trace_ledger_append(&ledger, &second, NULL) == PL_TRACE_LEDGER_INVALID_RECORD);
    assert(strcmp(pl_trace_ledger_status_name(PL_TRACE_LEDGER_OK), "ok") == 0);
    return 0;
}
