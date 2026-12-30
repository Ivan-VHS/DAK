#ifndef DUCK_SUBSYSTEM_REGISTRY_H
#define DUCK_SUBSYSTEM_REGISTRY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DUCK_SUBSYSTEM_REGISTRY_ABI_VERSION 1u
#define DUCK_SUBSYSTEM_MAX_RECORDS 64u

typedef enum duck_subsystem_maturity {
    DUCK_MATURITY_SPECIFIED = 0u,
    DUCK_MATURITY_IMPLEMENTED = 1u,
    DUCK_MATURITY_TESTED = 2u,
    DUCK_MATURITY_INTEGRATED = 3u,
    DUCK_MATURITY_RELEASE_VERIFIED = 4u
} duck_subsystem_maturity;

typedef enum duck_subsystem_evidence {
    DUCK_EVIDENCE_NONE = 0u,
    DUCK_EVIDENCE_SOURCE = 1u,
    DUCK_EVIDENCE_HOST_TESTS = 2u,
    DUCK_EVIDENCE_QEMU = 3u,
    DUCK_EVIDENCE_HARDWARE = 4u,
    DUCK_EVIDENCE_RELEASE = 5u
} duck_subsystem_evidence;

typedef enum duck_subsystem_flags {
    DUCK_SUBSYSTEM_FLAG_PRIVILEGED = 1u << 0,
    DUCK_SUBSYSTEM_FLAG_HARDWARE_BOUND = 1u << 1,
    DUCK_SUBSYSTEM_FLAG_USER_SPACE = 1u << 2,
    DUCK_SUBSYSTEM_FLAG_HOST_TOOLING = 1u << 3
} duck_subsystem_flags;

#define DUCK_SUBSYSTEM_FLAGS_KNOWN \
    (DUCK_SUBSYSTEM_FLAG_PRIVILEGED | DUCK_SUBSYSTEM_FLAG_HARDWARE_BOUND | \
     DUCK_SUBSYSTEM_FLAG_USER_SPACE | DUCK_SUBSYSTEM_FLAG_HOST_TOOLING)

typedef struct duck_subsystem_descriptor {
    const char *id;
    const char *name;
    uint64_t dependencies;
    uint32_t flags;
    uint8_t maturity;
    uint8_t evidence;
    uint16_t reserved;
} duck_subsystem_descriptor;

typedef struct duck_subsystem_registry {
    const duck_subsystem_descriptor *records;
    size_t count;
    uint32_t abi_version;
} duck_subsystem_registry;

typedef enum duck_subsystem_status {
    DUCK_SUBSYSTEM_OK = 0,
    DUCK_SUBSYSTEM_INVALID_ARGUMENT = -1,
    DUCK_SUBSYSTEM_INVALID_REGISTRY = -2,
    DUCK_SUBSYSTEM_INVALID_ID = -3,
    DUCK_SUBSYSTEM_DUPLICATE_ID = -4,
    DUCK_SUBSYSTEM_INVALID_DEPENDENCY = -5,
    DUCK_SUBSYSTEM_DEPENDENCY_CYCLE = -6,
    DUCK_SUBSYSTEM_INVALID_MATURITY = -7,
    DUCK_SUBSYSTEM_INVALID_EVIDENCE = -8,
    DUCK_SUBSYSTEM_UNKNOWN_FLAGS = -9
} duck_subsystem_status;

/* Generated from the canonical versioned JSON matrix at build time. */
extern const duck_subsystem_descriptor duck_subsystem_catalog[];
extern const size_t duck_subsystem_catalog_count;
extern const duck_subsystem_registry duck_subsystem_catalog_registry;

const duck_subsystem_registry *duck_subsystem_registry_default(void);
duck_subsystem_status duck_subsystem_registry_validate(
    const duck_subsystem_registry *registry
);
const duck_subsystem_descriptor *duck_subsystem_find(
    const duck_subsystem_registry *registry,
    const char *id
);

/*
 * Lookup is descriptive; advertisement is a stronger operation.
 * Every dependency must satisfy the requested levels. Privileged components
 * require integrated + QEMU evidence; hardware-bound components require
 * integrated + hardware evidence. Host tests never prove hardware support.
 */
bool duck_subsystem_can_advertise(
    const duck_subsystem_registry *registry,
    const char *id,
    duck_subsystem_maturity minimum_maturity,
    duck_subsystem_evidence minimum_evidence
);

const char *duck_subsystem_maturity_name(duck_subsystem_maturity maturity);
const char *duck_subsystem_evidence_name(duck_subsystem_evidence evidence);
const char *duck_subsystem_status_name(duck_subsystem_status status);

#ifdef __cplusplus
}
#endif

#endif
