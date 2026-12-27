#include "midi_file.h"

#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define FIXTURE_PATH "tests/fixtures/genref/harlem_after_dark.mid"
#define FIXTURE_CAPACITY (32u * 1024u)

int main(void) {
    unsigned char bytes[FIXTURE_CAPACITY];
    ventu_midi_event events[4096];
    ventu_midi_summary summary;
    FILE *file = fopen(FIXTURE_PATH, "rb");
    size_t byte_count;

    assert(file != NULL);
    byte_count = fread(bytes, 1u, sizeof(bytes), file);
    assert(ferror(file) == 0);
    assert(feof(file) != 0);
    assert(fclose(file) == 0);
    assert(byte_count >= 14u);

    memset(&summary, 0, sizeof(summary));
    assert(ventu_midi_parse(bytes, byte_count, events,
                            sizeof(events) / sizeof(events[0]),
                            &summary) == 0);

    assert(summary.format == 1u);
    assert(summary.track_count == 2u);
    assert(summary.ticks_per_quarter == 480u);
    assert(summary.event_count >= 100u);
    assert(summary.note_on_count > 0u);
    assert(summary.note_off_count > 0u);
    assert(summary.tempo_count > 0u);
    assert(summary.time_signature_count > 0u);

    puts("VENTUSAMPLE_GENREFLOW_MIDI_INTEROP:PASS");
    return 0;
}
