#ifndef VENTU_PRODUCTION_CATALOG_GUARD_H
#define VENTU_PRODUCTION_CATALOG_GUARD_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum VentuProductionIdStatus {
    VENTU_PRODUCTION_ID_OK = 0,
    VENTU_PRODUCTION_ID_EMPTY,
    VENTU_PRODUCTION_ID_TOO_LONG,
    VENTU_PRODUCTION_ID_INVALID_UTF8,
    VENTU_PRODUCTION_ID_INVALID_SYNTAX
} VentuProductionIdStatus;

/* Validates a UTF-8 catalog ID such as "МАСТЕРИНГ-01" without allocation. */
VentuProductionIdStatus ventu_production_id_validate(const char *id, size_t length);

/* Stable FNV-1a 32-bit identifier hash; returns zero for invalid input. */
uint32_t ventu_production_id_hash(const char *id, size_t length);

#ifdef __cplusplus
}
#endif

#endif
