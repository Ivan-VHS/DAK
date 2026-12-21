#include "ivhs_edge_abi.h"
#include <string.h>

int ivhs_edge_handler_v1(const ivhs_edge_context *context,
                         const uint8_t *input, size_t input_len,
                         uint8_t *output, size_t output_cap,
                         size_t *output_len) {
    if (context == NULL || context->abi_version != IVHS_CLOUD_ABI_VERSION ||
        input == NULL || output == NULL || output_len == NULL || input_len > output_cap) return -1;
    memcpy(output, input, input_len);
    *output_len = input_len;
    return 0;
}