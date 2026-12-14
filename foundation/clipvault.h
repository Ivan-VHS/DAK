#ifndef DAK_CLIPVAULT_H
#define DAK_CLIPVAULT_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define DAK_CLIPVAULT_MAX_ITEMS 128u
#define DAK_CLIPVAULT_MAX_TITLE_BYTES 96u
#define DAK_CLIPVAULT_MAX_TEXT_BYTES 4096u
typedef enum {
    DAK_CLIPVAULT_OK = 0,
    DAK_CLIPVAULT_INVALID_ARGUMENT = -1,
    DAK_CLIPVAULT_NOT_FOUND = -2,
    DAK_CLIPVAULT_FULL = -3,
    DAK_CLIPVAULT_ID_CONFLICT = -4
} dak_clipvault_status;
typedef struct {
    uint64_t id;
    uint64_t created_at_ms;
    uint32_t text_length;
    uint16_t title_length;
    uint8_t pinned;
    uint8_t used;
    char title[DAK_CLIPVAULT_MAX_TITLE_BYTES + 1u];
    char text[DAK_CLIPVAULT_MAX_TEXT_BYTES + 1u];
} dak_clipvault_entry;
typedef struct {
    uint64_t next_id;
    uint32_t count;
    dak_clipvault_entry entries[DAK_CLIPVAULT_MAX_ITEMS];
} dak_clipvault_store;
void dak_clipvault_init(dak_clipvault_store *store);
uint32_t dak_clipvault_count(const dak_clipvault_store *store);
dak_clipvault_status dak_clipvault_add(
    dak_clipvault_store *store, const char *title, uint32_t title_length,
    const char *text, uint32_t text_length, uint64_t created_at_ms,
    uint8_t pinned, uint64_t requested_id, uint64_t *id_out);
dak_clipvault_status dak_clipvault_update(
    dak_clipvault_store *store, uint64_t id, const char *title,
    uint32_t title_length, const char *text, uint32_t text_length);
dak_clipvault_status dak_clipvault_set_pinned(
    dak_clipvault_store *store, uint64_t id, uint8_t pinned);
dak_clipvault_status dak_clipvault_remove(dak_clipvault_store *store, uint64_t id);
dak_clipvault_status dak_clipvault_get_at(
    const dak_clipvault_store *store, uint32_t index, dak_clipvault_entry *entry_out);
dak_clipvault_status dak_clipvault_get_by_id(
    const dak_clipvault_store *store, uint64_t id, dak_clipvault_entry *entry_out);
#ifdef __cplusplus
}
#endif
#endif
