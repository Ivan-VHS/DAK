#include "product_identity.h"

static const dak_product_identity_v1 current_identity = {
    (uint32_t)sizeof(dak_product_identity_v1),
    DAK_PRODUCT_IDENTITY_VERSION,
    DAK_PRODUCT_ID
};

const dak_product_identity_v1 *dak_product_identity_current(void)
{
    return &current_identity;
}

int dak_product_identity_validate(
    const dak_product_identity_v1 *identity,
    size_t supplied_size
)
{
    if (identity == NULL ||
        supplied_size != sizeof(*identity) ||
        identity->struct_size != sizeof(*identity) ||
        identity->version != DAK_PRODUCT_IDENTITY_VERSION) {
        return 0;
    }

    return identity->product_id[0] == 'D' &&
        identity->product_id[1] == 'A' &&
        identity->product_id[2] == 'K' &&
        identity->product_id[3] == '\0';
}
