#include "evidence_record.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static pl_evidence_record valid_record(void) {
    pl_evidence_record record;
    memset(&record, 0, sizeof record);
    record.schema_version = PL_EVIDENCE_RECORD_V1;
    strcpy(record.repository, "Ivan-VHS/Pytyliki");
    strcpy(record.revision, "0123456789abcdef0123456789abcdef01234567");
    strcpy(record.source_path, "src/processor.c");
    strcpy(record.source_sha256, "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    record.source_size = 4096u;
    record.observed_at_ns = 1700000000000000000ull;
    record.kind = PL_EVIDENCE_OBSERVED;
    record.metric_count = 2u;
    strcpy(record.metrics[0].id, "cpu.core_count");
    strcpy(record.metrics[0].value, "16");
    strcpy(record.metrics[0].unit, "count");
    record.metrics[0].state = PL_EVIDENCE_VALUE_KNOWN;
    strcpy(record.metrics[1].id, "device.temperature");
    strcpy(record.metrics[1].unit, "celsius");
    record.metrics[1].state = PL_EVIDENCE_VALUE_UNKNOWN;
    return record;
}

int main(void) {
    pl_evidence_record record = valid_record();
    assert(pl_evidence_record_v1_validate(&record) == PL_EVIDENCE_OK);

    record.source_path[0] = '/';
    assert(pl_evidence_record_v1_validate(&record) == PL_EVIDENCE_INVALID);
    record = valid_record();
    strcpy(record.source_path, "src/../private.bin");
    assert(pl_evidence_record_v1_validate(&record) == PL_EVIDENCE_INVALID);
    record = valid_record();
    strcpy(record.source_sha256, "not-a-hash");
    assert(pl_evidence_record_v1_validate(&record) == PL_EVIDENCE_INVALID);
    record = valid_record();
    record.metrics[1].value[0] = '0';
    record.metrics[1].value[1] = '\0';
    assert(pl_evidence_record_v1_validate(&record) == PL_EVIDENCE_INVALID);
    record = valid_record();
    record.metrics[1].state = (pl_evidence_value_state)99;
    assert(pl_evidence_record_v1_validate(&record) == PL_EVIDENCE_INVALID);
    record = valid_record();
    strcpy(record.metrics[1].id, record.metrics[0].id);
    assert(pl_evidence_record_v1_validate(&record) == PL_EVIDENCE_CONFLICT);
    record = valid_record();
    record.metric_count = PL_EVIDENCE_MAX_METRICS + 1u;
    assert(pl_evidence_record_v1_validate(&record) == PL_EVIDENCE_LIMIT);
    record = valid_record();
    record.source_size = (uint64_t)PL_EVIDENCE_MAX_SOURCE_BYTES + 1u;
    assert(pl_evidence_record_v1_validate(&record) == PL_EVIDENCE_LIMIT);
    record = valid_record();
    assert(pl_evidence_record_v1_validate(NULL) == PL_EVIDENCE_INVALID);
    assert(strcmp(pl_evidence_status_name(PL_EVIDENCE_OK), "ok") == 0);

    puts("Pytyliki read-only evidence record tests passed.");
    return 0;
}
