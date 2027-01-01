#include "kremniy_elf64.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
    uint8_t output[KREMNIY_ELF64_PROBE_SIZE];
    size_t written = 0u;
    FILE *stream;
    kremniy_elf64_status status;

    if (argc != 3 || strcmp(argv[1], "--output") != 0) {
        (void)fprintf(stderr, "usage: pytyliki-elf64 --output <file>\n");
        return 2;
    }
    status = kremniy_emit_probe_elf64(output, sizeof(output), &written);
    if (status != KREMNIY_ELF64_OK) {
        (void)fprintf(stderr, "%s\n", kremniy_elf64_status_code(status));
        return 1;
    }
    stream = fopen(argv[2], "wb");
    if (stream == NULL) {
        (void)fprintf(stderr, "KREMNIY-ELF64-0001: cannot open output\n");
        return 2;
    }
    if (fwrite(output, 1u, written, stream) != written) {
        (void)fclose(stream);
        (void)fprintf(stderr, "KREMNIY-ELF64-0001: incomplete write\n");
        return 2;
    }
    if (fclose(stream) != 0) {
        (void)fprintf(stderr, "KREMNIY-ELF64-0001: output close failed\n");
        return 2;
    }
    (void)printf("KREMNIY_ELF64:PASS bytes=%zu\n", written);
    return 0;
}
