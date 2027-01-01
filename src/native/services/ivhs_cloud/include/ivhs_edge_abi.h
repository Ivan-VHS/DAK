#ifndef IVHS_EDGE_ABI_H
#define IVHS_EDGE_ABI_H
#include "ivhs_cloud.h"

/* Trusted C11 extension ABI. Modules are selected only from the configured
 * function directory; request data never becomes a module path. */
#define IVHS_EDGE_ABI_SYMBOL "ivhs_edge_handler_v1"
typedef int (*ivhs_edge_handler_v1_fn)(const ivhs_edge_context *context,
                                      const uint8_t *input, size_t input_len,
                                      uint8_t *output, size_t output_cap,
                                      size_t *output_len);
#endif