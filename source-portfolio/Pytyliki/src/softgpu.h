#ifndef PYTYLIKI_SOFTGPU_H
#define PYTYLIKI_SOFTGPU_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PL_SG_ABI_VERSION 1u
#define PL_SG_MAX_DIMENSION 4096u
#define PL_SG_MAX_ELEMENTS 16777216u
#define PL_SG_MAX_SCALAR_OPERATIONS UINT64_C(268435456)
#define PL_SG_DEFAULT_BUDGET_BYTES UINT64_C(268435456)
#define PL_SG_NAME_CAPACITY 64u
#define PL_SG_BACKEND_CAPACITY 32u
#define PL_SG_FIXED_ONE INT32_C(65536)

typedef enum {
    PL_SG_OK = 0,
    PL_SG_ERR_ARGUMENT = -1,
    PL_SG_ERR_CAPACITY = -2,
    PL_SG_ERR_OVERFLOW = -3,
    PL_SG_ERR_BUDGET = -4,
    PL_SG_ERR_IO = -5
} pl_sg_status;

enum {
    PL_SG_FEATURE_F32_VECTOR = 1u << 0,
    PL_SG_FEATURE_F32_MATRIX = 1u << 1,
    PL_SG_FEATURE_RGBA8_RASTER = 1u << 2
};

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t memory_budget_bytes;
    uint64_t completed_commands;
    uint64_t scalar_operations;
    uint64_t bytes_touched;
} pl_sg_context;

typedef struct {
    char name[PL_SG_NAME_CAPACITY];
    char backend[PL_SG_BACKEND_CAPACITY];
    uint32_t api_version;
    uint32_t max_width;
    uint32_t max_height;
    uint32_t feature_bits;
    uint32_t hardware_accelerated;
    uint64_t memory_budget_bytes;
} pl_sg_device_info;

typedef struct {
    uint8_t *pixels;
    size_t capacity_bytes;
    uint32_t width;
    uint32_t height;
    uint32_t stride_bytes;
} pl_sg_surface_rgba8;

/* This backend is a deterministic-order scalar CPU reference implementation.
 * It does not enumerate physical GPUs, load drivers, or use DMA/MMIO. */
pl_sg_status pl_sg_init(pl_sg_context *context, uint64_t memory_budget_bytes);
pl_sg_status pl_sg_query_device(const pl_sg_context *context,
                                pl_sg_device_info *device);
pl_sg_status pl_sg_write_report(FILE *output, const pl_sg_context *context);

pl_sg_status pl_sg_vector_add_f32(pl_sg_context *context, float *destination,
                                  const float *left, const float *right,
                                  size_t element_count);
pl_sg_status pl_sg_matrix_multiply_f32(pl_sg_context *context,
                                       float *destination,
                                       const float *left,
                                       const float *right,
                                       size_t rows, size_t inner,
                                       size_t columns);

pl_sg_status pl_sg_surface_validate(const pl_sg_surface_rgba8 *surface);
pl_sg_status pl_sg_surface_clear_rgba8(pl_sg_context *context,
                                       pl_sg_surface_rgba8 *surface,
                                       const uint8_t rgba[4]);
/* Coordinates are unsigned-domain Q16.16 pixel coordinates. */
pl_sg_status pl_sg_draw_triangle_rgba8(pl_sg_context *context,
                                       pl_sg_surface_rgba8 *surface,
                                       int32_t x0_q16, int32_t y0_q16,
                                       int32_t x1_q16, int32_t y1_q16,
                                       int32_t x2_q16, int32_t y2_q16,
                                       const uint8_t rgba[4]);

const char *pl_sg_status_name(pl_sg_status status);

#ifdef __cplusplus
}
#endif
#endif
