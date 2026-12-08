#include "dak_boot_evidence.h"
#include <string.h>
int dak_boot_evidence_is_stage1(const char *line, size_t length)
{
    static const char marker[] = "DAK_BOOT_OK stage=1";
    if (line == NULL) return 0;
    if (length > 0u && line[length - 1u] == '\r') --length;
    return length == sizeof(marker) - 1u && memcmp(line, marker, sizeof(marker) - 1u) == 0;
}