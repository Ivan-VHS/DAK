#include "serial.h"
#include "duckos/kernel.h"
void duckos_serial_init(void) { serial_init(); }
void duckos_serial_write(const char *text) { serial_write(text); }
void duckos_serial_hex(uint64_t value) { serial_write_hex(value); }
void duckos_serial_u64(uint64_t value) { serial_write_dec(value); }
