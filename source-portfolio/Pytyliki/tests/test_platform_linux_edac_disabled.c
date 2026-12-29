#include "platform_adapters.h"

#include <assert.h>

int main(void) {
    pl_tr_evidence_ledger ledger;
    size_t events_added = 99u;

    pl_tr_evidence_init(&ledger);
    assert(pl_tr_linux_edac_collect("/sys/devices/system/edac/mc",
                                    &ledger,
                                    &events_added) == -10);
    assert(events_added == 0u);
    assert(pl_tr_evidence_verify(&ledger) == PL_TR_EVIDENCE_OK);
    assert(pl_tr_linux_edac_collect(NULL, &ledger, &events_added) == -1);
    return 0;
}
