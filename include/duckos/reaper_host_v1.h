#ifndef DUCKOS_REAPER_HOST_V1_H
#define DUCKOS_REAPER_HOST_V1_H

/*
 * Source-compatibility path. The DAK header owns the implementation; keep
 * only names required by older callers here to avoid a second host shim.
 */
#include "dak/reaper_host_v1.h"

typedef DAKSyscallInterfaceV1 DuckOsSyscallInterfaceV1;

#define DUCKOS_SYS_WRITE DAK_SYS_WRITE
#define DUCKOS_SYS_READ  DAK_SYS_READ
#define DUCKOS_SYS_OPEN  DAK_SYS_OPEN
#define DUCKOS_SYS_CLOSE DAK_SYS_CLOSE

#define duckos_dabi_write dak_dabi_write
#define duckos_dabi_read dak_dabi_read
#define duckos_dabi_open dak_dabi_open
#define duckos_dabi_close dak_dabi_close
#define duckos_reaper_host_v1_init dak_reaper_host_v1_init

#endif
