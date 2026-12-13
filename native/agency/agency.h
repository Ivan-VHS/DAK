#ifndef DAK_AGENCY_H
#define DAK_AGENCY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DAK_AGENCY_VALUE_MAX 128u
#define DAK_AGENCY_TEXT_MAX 32u
#define DAK_AGENCY_HISTORY_MAX 48u
#define DAK_AGENCY_RECEIPTS_MAX 24u
#define DAK_AGENCY_RIGHT_READ  0x01u
#define DAK_AGENCY_RIGHT_EDIT  0x02u
#define DAK_AGENCY_RIGHT_SHARE 0x04u
#define DAK_AGENCY_RIGHT_PRIV  0x08u

typedef enum {
    DAK_AGENCY_OK = 0, DAK_AGENCY_INVALID, DAK_AGENCY_STALE,
    DAK_AGENCY_FULL, DAK_AGENCY_UNKNOWN, DAK_AGENCY_DENIED,
    DAK_AGENCY_CONFIRM
} dak_agency_status;

typedef struct {
    uint64_t revision;
    char author[DAK_AGENCY_TEXT_MAX];
    char operation[DAK_AGENCY_TEXT_MAX];
    char value[DAK_AGENCY_VALUE_MAX];
} dak_agency_revision;

typedef struct {
    dak_agency_revision history[DAK_AGENCY_HISTORY_MAX];
    size_t count;
    char preview[DAK_AGENCY_VALUE_MAX];
    uint64_t preview_base;
    bool preview_valid;
    unsigned attention_used;
    char attention_day[DAK_AGENCY_TEXT_MAX];
} dak_agency_store;

typedef struct {
    unsigned target_px;
    unsigned scale_percent;
    bool voice_primary;
    bool captions;
    bool one_hand;
    bool soft_contrast;
} dak_ui_policy;

typedef struct {
    char key[DAK_AGENCY_TEXT_MAX];
    char value[DAK_AGENCY_VALUE_MAX];
    char actor[DAK_AGENCY_TEXT_MAX];
    uint64_t logical_clock;
    bool valid;
} dak_shared_register;

typedef struct {
    char subject[DAK_AGENCY_TEXT_MAX];
    char field[DAK_AGENCY_TEXT_MAX];
    char purpose[DAK_AGENCY_TEXT_MAX];
    char destination[DAK_AGENCY_TEXT_MAX];
    bool valid;
} dak_privacy_record;

typedef struct {
    char id[DAK_AGENCY_TEXT_MAX];
    uint32_t requested_rights;
    bool irreversible;
    bool pending;
} dak_agent_intent;

void dak_agency_init(dak_agency_store *store, const char *initial);
dak_agency_status dak_agency_commit(dak_agency_store *store, const char *value,
    const char *author, const char *operation, uint64_t expected_revision);
dak_agency_status dak_agency_preview(dak_agency_store *store, const char *value);
dak_agency_status dak_agency_accept_preview(dak_agency_store *store,
    const char *author, const char *operation);
dak_agency_status dak_agency_restore(dak_agency_store *store, uint64_t revision,
    const char *author);
dak_ui_policy dak_ui_derive(bool vehicle, bool noisy, bool tired_eyes, bool one_hand);
dak_agency_status dak_rights_check(uint32_t requested, uint32_t granted, bool irreversible,
    bool human_confirmed);
dak_agency_status dak_agent_confirm(dak_agent_intent *intent, bool human_confirmed);
dak_agency_status dak_register_merge(dak_shared_register *current,
    const dak_shared_register *incoming);
bool dak_attention_allow(dak_agency_store *store, const char *day, unsigned budget, bool urgent);
dak_agency_status dak_privacy_record_add(dak_privacy_record *record, const char *subject,
    const char *field, const char *purpose, const char *destination);
void dak_privacy_forget(dak_privacy_record *records, size_t count, const char *subject);

#endif
