#include "preservation_manifest.h"
#include <assert.h>
#include <string.h>
int main(void) {
    const char payload[] = "preserve original bytes";
    pl_preservation_record record;
    char json[512];
    assert(pl_preservation_measure("asset-001", payload, sizeof(payload)-1u,
        PL_PRESERVATION_AUDIO, &record) == 0);
    assert(record.byte_size == sizeof(payload)-1u);
    assert(pl_preservation_verify(&record, payload, sizeof(payload)-1u) == 0);
    assert(pl_preservation_verify(&record, "changed", 7u) == 1);
    assert(pl_preservation_json(&record, json, sizeof(json)) > 1u);
    assert(strstr(json, "\"source_modified\":false") != NULL);
    assert(pl_preservation_json(&record, json, 1u) > 1u);
    assert(pl_preservation_measure("../escape", payload, sizeof(payload)-1u,
        PL_PRESERVATION_AUDIO, &record) == -1);
    assert(pl_preservation_measure("asset-002", NULL, 0u,
        PL_PRESERVATION_DATASET, &record) == 0);
    assert(pl_preservation_verify(&record, NULL, 0u) == 0);
    return 0;
}
