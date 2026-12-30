#include "softgpu.h"

#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static int pl_sg_context_valid(const pl_sg_context *context) {
    return context != NULL &&
           context->abi_version == PL_SG_ABI_VERSION &&
           context->struct_size == (uint32_t)sizeof(*context) &&
           context->memory_budget_bytes > 0u;
}

static int pl_sg_mul_size(size_t left, size_t right, size_t *result) {
    if (result == NULL || (right != 0u && left > SIZE_MAX / right)) {
        return 0;
    }
    *result = left * right;
    return 1;
}

static int pl_sg_add_size(size_t left, size_t right, size_t *result) {
    if (result == NULL || left > SIZE_MAX - right) {
        return 0;
    }
    *result = left + right;
    return 1;
}

static int pl_sg_budget_allows(const pl_sg_context *context, size_t bytes) {
    return pl_sg_context_valid(context) &&
           (uint64_t)bytes <= context->memory_budget_bytes;
}

static void pl_sg_account(pl_sg_context *context, uint64_t operations,
                          uint64_t bytes) {
    const uint64_t maximum = (uint64_t)INT64_MAX;
    if (context->completed_commands < maximum) {
        context->completed_commands += 1u;
    }
    if (context->scalar_operations <= maximum &&
        operations <= maximum - context->scalar_operations) {
        context->scalar_operations += operations;
    } else {
        context->scalar_operations = maximum;
    }
    if (context->bytes_touched <= maximum &&
        bytes <= maximum - context->bytes_touched) {
        context->bytes_touched += bytes;
    } else {
        context->bytes_touched = maximum;
    }
}

pl_sg_status pl_sg_init(pl_sg_context *context, uint64_t memory_budget_bytes) {
    if (context == NULL) {
        return PL_SG_ERR_ARGUMENT;
    }
    if (memory_budget_bytes == 0u) {
        memory_budget_bytes = PL_SG_DEFAULT_BUDGET_BYTES;
    }
    if (memory_budget_bytes > (uint64_t)SIZE_MAX) {
        return PL_SG_ERR_CAPACITY;
    }
    (void)memset(context, 0, sizeof(*context));
    context->abi_version = PL_SG_ABI_VERSION;
    context->struct_size = (uint32_t)sizeof(*context);
    context->memory_budget_bytes = memory_budget_bytes;
    return PL_SG_OK;
}

pl_sg_status pl_sg_query_device(const pl_sg_context *context,
                                pl_sg_device_info *device) {
    if (!pl_sg_context_valid(context) || device == NULL) {
        return PL_SG_ERR_ARGUMENT;
    }
    (void)memset(device, 0, sizeof(*device));
    (void)snprintf(device->name, sizeof(device->name),
                   "%s", "Pytyliki Software GPU");
    (void)snprintf(device->backend, sizeof(device->backend),
                   "%s", "cpu-scalar");
    device->api_version = PL_SG_ABI_VERSION;
    device->max_width = PL_SG_MAX_DIMENSION;
    device->max_height = PL_SG_MAX_DIMENSION;
    device->feature_bits = PL_SG_FEATURE_F32_VECTOR |
                           PL_SG_FEATURE_F32_MATRIX |
                           PL_SG_FEATURE_RGBA8_RASTER;
    device->hardware_accelerated = 0u;
    device->memory_budget_bytes = context->memory_budget_bytes;
    return PL_SG_OK;
}

pl_sg_status pl_sg_write_report(FILE *output, const pl_sg_context *context) {
    if (output == NULL || !pl_sg_context_valid(context)) {
        return PL_SG_ERR_ARGUMENT;
    }
    if (fprintf(output,
        "{\n"
        "  \"schema\": \"pytyliki.softgpu-device-report.v1\",\n"
        "  \"provider\": \"pytyliki-softgpu\",\n"
        "  \"backend\": \"cpu-scalar\",\n"
        "  \"device_name\": \"Pytyliki Software GPU\",\n"
        "  \"api_version\": %u,\n"
        "  \"max_width\": %u,\n"
        "  \"max_height\": %u,\n"
        "  \"memory_budget_bytes\": %" PRIu64 ",\n"
        "  \"feature_bits\": %u,\n"
        "  \"hardware_accelerated\": false,\n"
        "  \"controls_performed\": false,\n"
        "  \"completed_commands\": %" PRIu64 ",\n"
        "  \"scalar_operations\": %" PRIu64 ",\n"
        "  \"bytes_touched\": %" PRIu64 "\n"
        "}\n",
        PL_SG_ABI_VERSION, PL_SG_MAX_DIMENSION, PL_SG_MAX_DIMENSION,
        context->memory_budget_bytes,
        PL_SG_FEATURE_F32_VECTOR | PL_SG_FEATURE_F32_MATRIX |
            PL_SG_FEATURE_RGBA8_RASTER,
        context->completed_commands, context->scalar_operations,
        context->bytes_touched) < 0) {
        return PL_SG_ERR_IO;
    }
    return PL_SG_OK;
}

pl_sg_status pl_sg_vector_add_f32(pl_sg_context *context, float *destination,
                                  const float *left, const float *right,
                                  size_t element_count) {
    size_t one_buffer_bytes;
    size_t total_bytes;
    size_t i;
    if (!pl_sg_context_valid(context) || destination == NULL ||
        left == NULL || right == NULL || element_count == 0u) {
        return PL_SG_ERR_ARGUMENT;
    }
    if (element_count > (size_t)PL_SG_MAX_ELEMENTS ||
        !pl_sg_mul_size(element_count, sizeof(float), &one_buffer_bytes) ||
        !pl_sg_mul_size(one_buffer_bytes, 3u, &total_bytes)) {
        return PL_SG_ERR_CAPACITY;
    }
    if (!pl_sg_budget_allows(context, total_bytes)) {
        return PL_SG_ERR_BUDGET;
    }
    for (i = 0u; i < element_count; ++i) {
        destination[i] = left[i] + right[i];
    }
    pl_sg_account(context, (uint64_t)element_count,
                  (uint64_t)one_buffer_bytes * 3u);
    return PL_SG_OK;
}

pl_sg_status pl_sg_matrix_multiply_f32(pl_sg_context *context,
                                       float *destination,
                                       const float *left,
                                       const float *right,
                                       size_t rows, size_t inner,
                                       size_t columns) {
    size_t left_count;
    size_t right_count;
    size_t output_count;
    size_t left_bytes;
    size_t right_bytes;
    size_t output_bytes;
    size_t total_bytes;
    size_t operations;
    size_t row;
    size_t column;
    size_t k;
    if (!pl_sg_context_valid(context) || destination == NULL ||
        left == NULL || right == NULL || rows == 0u || inner == 0u ||
        columns == 0u || destination == left || destination == right) {
        return PL_SG_ERR_ARGUMENT;
    }
    if (rows > (size_t)PL_SG_MAX_DIMENSION ||
        inner > (size_t)PL_SG_MAX_DIMENSION ||
        columns > (size_t)PL_SG_MAX_DIMENSION ||
        !pl_sg_mul_size(rows, inner, &left_count) ||
        !pl_sg_mul_size(inner, columns, &right_count) ||
        !pl_sg_mul_size(rows, columns, &output_count) ||
        left_count > (size_t)PL_SG_MAX_ELEMENTS ||
        right_count > (size_t)PL_SG_MAX_ELEMENTS ||
        output_count > (size_t)PL_SG_MAX_ELEMENTS ||
        !pl_sg_mul_size(output_count, inner, &operations) ||
        (uint64_t)operations > PL_SG_MAX_SCALAR_OPERATIONS ||
        !pl_sg_mul_size(left_count, sizeof(float), &left_bytes) ||
        !pl_sg_mul_size(right_count, sizeof(float), &right_bytes) ||
        !pl_sg_mul_size(output_count, sizeof(float), &output_bytes) ||
        !pl_sg_add_size(left_bytes, right_bytes, &total_bytes) ||
        !pl_sg_add_size(total_bytes, output_bytes, &total_bytes)) {
        return PL_SG_ERR_CAPACITY;
    }
    if (!pl_sg_budget_allows(context, total_bytes)) {
        return PL_SG_ERR_BUDGET;
    }
    for (row = 0u; row < rows; ++row) {
        for (column = 0u; column < columns; ++column) {
            float sum = 0.0f;
            for (k = 0u; k < inner; ++k) {
                sum += left[row * inner + k] * right[k * columns + column];
            }
            destination[row * columns + column] = sum;
        }
    }
    pl_sg_account(context, (uint64_t)operations, (uint64_t)total_bytes);
    return PL_SG_OK;
}

pl_sg_status pl_sg_surface_validate(const pl_sg_surface_rgba8 *surface) {
    size_t row_bytes;
    size_t required_bytes;
    if (surface == NULL || surface->pixels == NULL ||
        surface->width == 0u || surface->height == 0u ||
        surface->width > PL_SG_MAX_DIMENSION ||
        surface->height > PL_SG_MAX_DIMENSION ||
        !pl_sg_mul_size((size_t)surface->width, 4u, &row_bytes) ||
        (size_t)surface->stride_bytes < row_bytes ||
        !pl_sg_mul_size((size_t)surface->height,
                        (size_t)surface->stride_bytes, &required_bytes) ||
        required_bytes > surface->capacity_bytes) {
        return PL_SG_ERR_ARGUMENT;
    }
    return PL_SG_OK;
}

pl_sg_status pl_sg_surface_clear_rgba8(pl_sg_context *context,
                                       pl_sg_surface_rgba8 *surface,
                                       const uint8_t rgba[4]) {
    size_t row_bytes;
    uint32_t y;
    if (!pl_sg_context_valid(context) || rgba == NULL ||
        pl_sg_surface_validate(surface) != PL_SG_OK) {
        return PL_SG_ERR_ARGUMENT;
    }
    if (!pl_sg_mul_size((size_t)surface->width, 4u, &row_bytes)) {
        return PL_SG_ERR_OVERFLOW;
    }
    if (!pl_sg_budget_allows(context,
            row_bytes * (size_t)surface->height)) {
        return PL_SG_ERR_BUDGET;
    }
    for (y = 0u; y < surface->height; ++y) {
        uint8_t *row = surface->pixels +
            (size_t)y * (size_t)surface->stride_bytes;
        uint32_t x;
        for (x = 0u; x < surface->width; ++x) {
            uint8_t *pixel = row + (size_t)x * 4u;
            pixel[0] = rgba[0];
            pixel[1] = rgba[1];
            pixel[2] = rgba[2];
            pixel[3] = rgba[3];
        }
    }
    pl_sg_account(context, (uint64_t)surface->width *
                  (uint64_t)surface->height,
                  (uint64_t)(row_bytes * (size_t)surface->height));
    return PL_SG_OK;
}

static int64_t pl_sg_edge(int32_t ax, int32_t ay, int32_t bx, int32_t by,
                          int64_t px, int64_t py) {
    return ((px - (int64_t)ax) * ((int64_t)by - (int64_t)ay)) -
           ((py - (int64_t)ay) * ((int64_t)bx - (int64_t)ax));
}

static int pl_sg_vertex_valid(int32_t x, int32_t y,
                              const pl_sg_surface_rgba8 *surface) {
    int64_t max_x = (int64_t)surface->width * (int64_t)PL_SG_FIXED_ONE;
    int64_t max_y = (int64_t)surface->height * (int64_t)PL_SG_FIXED_ONE;
    return x >= 0 && y >= 0 && (int64_t)x <= max_x &&
           (int64_t)y <= max_y;
}

pl_sg_status pl_sg_draw_triangle_rgba8(pl_sg_context *context,
                                       pl_sg_surface_rgba8 *surface,
                                       int32_t x0_q16, int32_t y0_q16,
                                       int32_t x1_q16, int32_t y1_q16,
                                       int32_t x2_q16, int32_t y2_q16,
                                       const uint8_t rgba[4]) {
    int64_t area;
    int64_t orientation;
    int32_t min_x_q16;
    int32_t min_y_q16;
    int32_t max_x_q16;
    int32_t max_y_q16;
    uint32_t min_x;
    uint32_t min_y;
    uint32_t max_x;
    uint32_t max_y;
    uint32_t x;
    uint32_t y;
    uint64_t touched = 0u;
    if (!pl_sg_context_valid(context) || rgba == NULL ||
        pl_sg_surface_validate(surface) != PL_SG_OK) {
        return PL_SG_ERR_ARGUMENT;
    }
    if (!pl_sg_vertex_valid(x0_q16, y0_q16, surface) ||
        !pl_sg_vertex_valid(x1_q16, y1_q16, surface) ||
        !pl_sg_vertex_valid(x2_q16, y2_q16, surface)) {
        return PL_SG_ERR_ARGUMENT;
    }
    area = pl_sg_edge(x0_q16, y0_q16, x1_q16, y1_q16,
                      (int64_t)x2_q16, (int64_t)y2_q16);
    if (area == 0) {
        return PL_SG_OK;
    }
    orientation = area > 0 ? INT64_C(1) : -INT64_C(1);
    min_x_q16 = x0_q16 < x1_q16 ? x0_q16 : x1_q16;
    min_x_q16 = min_x_q16 < x2_q16 ? min_x_q16 : x2_q16;
    min_y_q16 = y0_q16 < y1_q16 ? y0_q16 : y1_q16;
    min_y_q16 = min_y_q16 < y2_q16 ? min_y_q16 : y2_q16;
    max_x_q16 = x0_q16 > x1_q16 ? x0_q16 : x1_q16;
    max_x_q16 = max_x_q16 > x2_q16 ? max_x_q16 : x2_q16;
    max_y_q16 = y0_q16 > y1_q16 ? y0_q16 : y1_q16;
    max_y_q16 = max_y_q16 > y2_q16 ? max_y_q16 : y2_q16;
    min_x = (uint32_t)(min_x_q16 / PL_SG_FIXED_ONE);
    min_y = (uint32_t)(min_y_q16 / PL_SG_FIXED_ONE);
    max_x = (uint32_t)(max_x_q16 / PL_SG_FIXED_ONE);
    max_y = (uint32_t)(max_y_q16 / PL_SG_FIXED_ONE);
    if (max_x >= surface->width) { max_x = surface->width - 1u; }
    if (max_y >= surface->height) { max_y = surface->height - 1u; }
    if (min_x >= surface->width || min_y >= surface->height) {
        return PL_SG_OK;
    }
    if ((uint64_t)(max_x - min_x + 1u) *
        (uint64_t)(max_y - min_y + 1u) * 4u >
        context->memory_budget_bytes) {
        return PL_SG_ERR_BUDGET;
    }
    for (y = min_y; y <= max_y; ++y) {
        int64_t py = (int64_t)y * (int64_t)PL_SG_FIXED_ONE +
                     (int64_t)(PL_SG_FIXED_ONE / 2);
        uint8_t *row = surface->pixels +
            (size_t)y * (size_t)surface->stride_bytes;
        for (x = min_x; x <= max_x; ++x) {
            int64_t px = (int64_t)x * (int64_t)PL_SG_FIXED_ONE +
                         (int64_t)(PL_SG_FIXED_ONE / 2);
            int64_t w0 = pl_sg_edge(x1_q16, y1_q16, x2_q16, y2_q16, px, py);
            int64_t w1 = pl_sg_edge(x2_q16, y2_q16, x0_q16, y0_q16, px, py);
            int64_t w2 = pl_sg_edge(x0_q16, y0_q16, x1_q16, y1_q16, px, py);
            if (w0 * orientation >= 0 && w1 * orientation >= 0 &&
                w2 * orientation >= 0) {
                uint8_t *pixel = row + (size_t)x * 4u;
                pixel[0] = rgba[0];
                pixel[1] = rgba[1];
                pixel[2] = rgba[2];
                pixel[3] = rgba[3];
                touched += 1u;
            }
        }
    }
    pl_sg_account(context, touched, touched * 4u);
    return PL_SG_OK;
}

const char *pl_sg_status_name(pl_sg_status status) {
    switch (status) {
        case PL_SG_OK: return "ok";
        case PL_SG_ERR_ARGUMENT: return "invalid_argument";
        case PL_SG_ERR_CAPACITY: return "capacity";
        case PL_SG_ERR_OVERFLOW: return "overflow";
        case PL_SG_ERR_BUDGET: return "budget";
        case PL_SG_ERR_IO: return "io";
        default: return "unknown";
    }
}
