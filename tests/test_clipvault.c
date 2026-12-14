#include "../foundation/clipvault.h"
#include <assert.h>
#include <stdint.h>

int main(void)
{
    dak_clipvault_store store;
    dak_clipvault_init(&store);
    assert(dak_clipvault_count(&store) == 0u);

    uint64_t first_id = 0u;
    static const char title[] = "Pinned note";
    static const char text[] = "The text survives an application restart.";
    assert(dak_clipvault_add(&store, title, (uint32_t)(sizeof title - 1u),
        text, (uint32_t)(sizeof text - 1u), 100u, 1u, 0u, &first_id) == DAK_CLIPVAULT_OK);
    assert(first_id != 0u && dak_clipvault_count(&store) == 1u);

    dak_clipvault_entry entry;
    assert(dak_clipvault_get_by_id(&store, first_id, &entry) == DAK_CLIPVAULT_OK);
    assert(entry.pinned == 1u && entry.text_length == sizeof text - 1u);
    assert(entry.text[entry.text_length] == '\0');

    static const char revised[] = "Updated text.";
    assert(dak_clipvault_update(&store, first_id, title, (uint32_t)(sizeof title - 1u),
        revised, (uint32_t)(sizeof revised - 1u)) == DAK_CLIPVAULT_OK);
    assert(dak_clipvault_get_at(&store, 0u, &entry) == DAK_CLIPVAULT_OK);
    assert(entry.text_length == sizeof revised - 1u);
    assert(dak_clipvault_set_pinned(&store, first_id, 0u) == DAK_CLIPVAULT_OK);
    assert(dak_clipvault_remove(&store, first_id) == DAK_CLIPVAULT_OK);
    assert(dak_clipvault_count(&store) == 0u);
    assert(dak_clipvault_get_by_id(&store, first_id, &entry) == DAK_CLIPVAULT_NOT_FOUND);

    dak_clipvault_init(&store);
    uint64_t id = 0u;
    static const char tiny_title[] = "x";
    static const char tiny_text[] = "y";
    assert(dak_clipvault_add(&store, tiny_title, 1u, tiny_text, 1u,
        1u, 0u, 0u, &id) == DAK_CLIPVAULT_OK);
    for (uint32_t index = 1u; index < DAK_CLIPVAULT_MAX_ITEMS; ++index) {
        assert(dak_clipvault_add(&store, tiny_title, 1u, tiny_text, 1u,
            (uint64_t)index + 1u, 1u, 0u, &id) == DAK_CLIPVAULT_OK);
    }
    assert(dak_clipvault_count(&store) == DAK_CLIPVAULT_MAX_ITEMS);
    assert(dak_clipvault_add(&store, tiny_title, 1u, tiny_text, 1u,
        UINT64_C(9999), 1u, 0u, &id) == DAK_CLIPVAULT_OK);
    assert(dak_clipvault_get_by_id(&store, 1u, &entry) == DAK_CLIPVAULT_NOT_FOUND);
    assert(dak_clipvault_count(&store) == DAK_CLIPVAULT_MAX_ITEMS);

    dak_clipvault_init(&store);
    for (uint32_t index = 0u; index < DAK_CLIPVAULT_MAX_ITEMS; ++index) {
        assert(dak_clipvault_add(&store, tiny_title, 1u, tiny_text, 1u,
            (uint64_t)index + 1u, 1u, 0u, &id) == DAK_CLIPVAULT_OK);
    }
    assert(dak_clipvault_add(&store, tiny_title, 1u, tiny_text, 1u,
        UINT64_C(9999), 1u, 0u, &id) == DAK_CLIPVAULT_FULL);
    assert(dak_clipvault_add(&store, tiny_title, 1u, tiny_text, 1u,
        1u, 1u, 0u, 0) == DAK_CLIPVAULT_INVALID_ARGUMENT);
    return 0;
}
