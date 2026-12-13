#include "dak_agency.h"

#include <assert.h>
#include <string.h>

int main(void) {
    dak_agency_store store;
    dak_ui_policy ui;
    dak_shared_register current = {0}, incoming = {0};
    dak_privacy_record receipts[2] = {{0}};
    dak_agent_intent intent = {"proposal-1", DAK_AGENCY_RIGHT_SHARE, true, true};

    dak_agency_init(&store, "appearance=normal");
    assert(dak_agency_preview(&store, "appearance=soft") == DAK_AGENCY_OK);
    assert(strcmp(store.history[0].value, "appearance=normal") == 0);
    assert(dak_agency_accept_preview(&store, "user", "preview-commit") == DAK_AGENCY_OK);
    assert(dak_agency_restore(&store, 0u, "user") == DAK_AGENCY_OK);
    assert(strcmp(store.history[2].value, "appearance=normal") == 0);
    assert(dak_agency_commit(&store, "theme=yellow", "user", "settings", 0u) == DAK_AGENCY_STALE);

    ui = dak_ui_derive(true, true, true, true);
    assert(ui.target_px >= 56u && ui.voice_primary && ui.captions && ui.soft_contrast);
    assert(dak_rights_check(DAK_AGENCY_RIGHT_SHARE, DAK_AGENCY_RIGHT_READ, false, false) == DAK_AGENCY_DENIED);
    assert(dak_rights_check(DAK_AGENCY_RIGHT_SHARE, DAK_AGENCY_RIGHT_SHARE, true, false) == DAK_AGENCY_CONFIRM);
    assert(dak_agent_confirm(&intent, false) == DAK_AGENCY_CONFIRM);
    assert(dak_agent_confirm(&intent, true) == DAK_AGENCY_OK);

    incoming.valid = true;
    strcpy(incoming.key, "layout");
    strcpy(incoming.value, "compact");
    strcpy(incoming.actor, "zoe");
    incoming.logical_clock = 2u;
    assert(dak_register_merge(&current, &incoming) == DAK_AGENCY_OK);
    assert(strcmp(current.value, "compact") == 0);

    assert(dak_attention_allow(&store, "day-1", 1u, false));
    assert(!dak_attention_allow(&store, "day-1", 1u, false));
    assert(dak_attention_allow(&store, "day-1", 1u, true));

    assert(dak_privacy_record_add(&receipts[0], "session-1", "context",
                                  "workspace-personalization", "local") == DAK_AGENCY_OK);
    dak_privacy_forget(receipts, 2u, "session-1");
    assert(!receipts[0].valid);
    return 0;
}
