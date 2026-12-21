#ifdef NDEBUG
#undef NDEBUG
#endif

#include "memento/rift.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FILE *open_file(const char *path, const char *mode)
{
#ifdef _MSC_VER
    FILE *file = NULL;
    if (fopen_s(&file, path, mode) != 0) return NULL;
    return file;
#else
    return fopen(path, mode);
#endif
}

static rift_sticker make_sticker(const char *id, const char *title)
{
    rift_sticker sticker;
    memset(&sticker, 0, sizeof(sticker));
    (void)snprintf(sticker.id, sizeof(sticker.id), "%s", id);
    (void)snprintf(sticker.title, sizeof(sticker.title), "%s", title);
    (void)snprintf(sticker.body, sizeof(sticker.body), "%s", "Capsule persistence test");
    (void)snprintf(sticker.tags[0], sizeof(sticker.tags[0]), "%s", "capsule");
    sticker.tag_count = 1u;
    sticker.type = (uint8_t)RIFT_TYPE_TASK;
    sticker.status = (uint8_t)RIFT_STATUS_ACTIVE;
    sticker.priority = 7;
    sticker.created_ms = 100u;
    sticker.updated_ms = 100u;
    sticker.due_epoch_ms = 250u;
    sticker.half_life_ms = 500u;
    sticker.mass = 1.25;
    sticker.position_x = 12.5;
    sticker.position_y = -4.0;
    return sticker;
}

int main(void)
{
    const char *path = "memento-capsule-test.bin";
    const char *temporary = "memento-capsule-test.bin.tmp";
    rift_workspace *source = (rift_workspace *)calloc(1u, sizeof(*source));
    rift_workspace *loaded = (rift_workspace *)calloc(1u, sizeof(*loaded));
    rift_workspace *guarded = (rift_workspace *)calloc(1u, sizeof(*guarded));
    rift_sticker first = make_sticker("task-001", "Persisted task");
    rift_sticker sentinel = make_sticker("sentinel", "Keep this workspace");
    FILE *file;
    int byte;

    fprintf(stderr, "Capsule test stage 0: allocated workspaces\\n");
    assert(source != NULL && loaded != NULL && guarded != NULL);
    (void)remove(path);
    (void)remove(temporary);

    rift_workspace_init(source);
    assert(rift_workspace_add(source, &first) == RIFT_OK);
    source->revision = 17u;
    source->last_sync_ms = 900u;
    fprintf(stderr, "Capsule test stage 1: source initialized\\n");
    assert(rift_workspace_save(path, source) == RIFT_OK);
    fprintf(stderr, "Capsule test stage 2: save completed\\n");

    rift_workspace_init(loaded);
    assert(rift_workspace_load(path, loaded) == RIFT_OK);
    fprintf(stderr, "Capsule test stage 3: roundtrip loaded\\n");
    assert(loaded->count == 1u);
    assert(loaded->revision == 17u);
    assert(loaded->last_sync_ms == 900u);
    assert(strcmp(loaded->stickers[0].id, "task-001") == 0);
    assert(strcmp(loaded->stickers[0].title, "Persisted task") == 0);
    assert(loaded->stickers[0].mass == 1.25);
    assert(loaded->stickers[0].position_x == 12.5);
    assert(loaded->stickers[0].position_y == -4.0);
    assert(strcmp(loaded->stickers[0].tags[0], "capsule") == 0);

    rift_workspace_init(guarded);
    assert(rift_workspace_add(guarded, &sentinel) == RIFT_OK);
    guarded->revision = 33u;

    file = open_file(path, "r+b");
    assert(file != NULL);
    assert(fseek(file, 40L, SEEK_SET) == 0);
    byte = fgetc(file);
    assert(byte != EOF);
    assert(fseek(file, 40L, SEEK_SET) == 0);
    assert(fputc(byte ^ 0x01, file) != EOF);
    assert(fclose(file) == 0);

    fprintf(stderr, "Capsule test stage 4: file corrupted\\n");
    assert(rift_workspace_load(path, guarded) == RIFT_CORRUPT_STORE);
    fprintf(stderr, "Capsule test stage 5: corruption rejected\\n");
    assert(guarded->count == 1u);
    assert(guarded->revision == 33u);
    assert(strcmp(guarded->stickers[0].id, "sentinel") == 0);

    (void)remove(path);
    (void)remove(temporary);
    free(source);
    free(loaded);
    free(guarded);
    return 0;
}
