#ifndef DAK_PRODUCT_IDENTITY_H
#define DAK_PRODUCT_IDENTITY_H

#include <stddef.h>
#include <stdint.h>

#define DAK_PRODUCT_IDENTITY_VERSION 1u
#define DAK_PRODUCT_ID "DAK"

typedef struct dak_product_identity_v1 {
    uint32_t struct_size;
    uint32_t version;
    char product_id[4];
} dak_product_identity_v1;

/* Stable v1 machine identifier embedded in every first-party Duck boot image. */
const dak_product_identity_v1 *dak_product_identity_current(void);

/* Validate the complete fixed-width identity record before displaying/using it. */
int dak_product_identity_validate(
    const dak_product_identity_v1 *identity,
    size_t supplied_size
);

#endif
