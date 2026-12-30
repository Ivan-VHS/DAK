#include "softgpu.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_device_and_report(void) {
    pl_sg_context context;
    pl_sg_device_info device;
    FILE *report;
    char output[2048];
    size_t read_count;
    assert(pl_sg_init(&context, UINT64_C(1048576)) == PL_SG_OK);
    assert(pl_sg_query_device(&context, &device) == PL_SG_OK);
    assert(strcmp(device.backend, "cpu-scalar") == 0);
    assert(device.hardware_accelerated == 0u);
    assert(device.max_width == PL_SG_MAX_DIMENSION);
    report = tmpfile();
    assert(report != NULL);
    assert(pl_sg_write_report(report, &context) == PL_SG_OK);
    assert(fflush(report) == 0);
    assert(fseek(report, 0L, SEEK_SET) == 0);
    read_count = fread(output, 1u, sizeof(output) - 1u, report);
    output[read_count] = '\0';
    assert(strstr(output, "pytyliki.softgpu-device-report.v1") != NULL);
    assert(strstr(output, "\"hardware_accelerated\": false") != NULL);
    assert(fclose(report) == 0);
}

static void test_vector_and_matrix(void) {
    pl_sg_context context;
    const float left[] = {1.0f, 2.0f, 3.0f, 4.0f};
    const float right[] = {5.0f, 6.0f, 7.0f, 8.0f};
    float output[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    const float matrix_left[] = {1.0f, 2.0f, 3.0f, 4.0f};
    const float matrix_right[] = {5.0f, 6.0f, 7.0f, 8.0f};
    float matrix_output[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    assert(pl_sg_init(&context, UINT64_C(1048576)) == PL_SG_OK);
    assert(pl_sg_vector_add_f32(&context, output, left, right, 4u) == PL_SG_OK);
    assert(output[0] == 6.0f && output[3] == 12.0f);
    assert(pl_sg_matrix_multiply_f32(&context, matrix_output,
        matrix_left, matrix_right, 2u, 2u, 2u) == PL_SG_OK);
    assert(matrix_output[0] == 19.0f && matrix_output[1] == 22.0f);
    assert(matrix_output[2] == 43.0f && matrix_output[3] == 50.0f);
    assert(context.completed_commands == 2u);
    assert(pl_sg_vector_add_f32(&context, output, left, right,
        (size_t)PL_SG_MAX_ELEMENTS + 1u) == PL_SG_ERR_CAPACITY);
}

static void test_software_rasterizer(void) {
    pl_sg_context context;
    uint8_t pixels[8u * 8u * 4u];
    const uint8_t background[4] = {0u, 0u, 0u, 255u};
    const uint8_t foreground[4] = {255u, 64u, 32u, 255u};
    pl_sg_surface_rgba8 surface = {
        pixels, sizeof(pixels), 8u, 8u, 8u * 4u
    };
    size_t center;
    assert(pl_sg_init(&context, UINT64_C(4096)) == PL_SG_OK);
    assert(pl_sg_surface_clear_rgba8(&context, &surface, background) == PL_SG_OK);
    assert(pl_sg_draw_triangle_rgba8(&context, &surface,
        1 * PL_SG_FIXED_ONE, 1 * PL_SG_FIXED_ONE,
        7 * PL_SG_FIXED_ONE, 1 * PL_SG_FIXED_ONE,
        4 * PL_SG_FIXED_ONE, 7 * PL_SG_FIXED_ONE,
        foreground) == PL_SG_OK);
    center = ((size_t)3u * 8u + 4u) * 4u;
    assert(pixels[center] == foreground[0]);
    assert(pixels[center + 1u] == foreground[1]);
    assert(pixels[center + 2u] == foreground[2]);
    assert(pixels[center + 3u] == foreground[3]);
    assert(pixels[0] == background[0]);
}

static void test_validation_and_budget(void) {
    pl_sg_context context;
    const float values[] = {1.0f, 2.0f};
    float output[] = {0.0f, 0.0f};
    assert(pl_sg_init(&context, 8u) == PL_SG_OK);
    assert(pl_sg_vector_add_f32(&context, output, values, values, 2u) ==
           PL_SG_ERR_BUDGET);
    assert(pl_sg_init(NULL, 1u) == PL_SG_ERR_ARGUMENT);
    assert(pl_sg_query_device(NULL, NULL) == PL_SG_ERR_ARGUMENT);
    assert(pl_sg_status_name(PL_SG_ERR_IO)[0] == 'i');
}

int main(void) {
    test_device_and_report();
    test_vector_and_matrix();
    test_software_rasterizer();
    test_validation_and_budget();
    puts("Pytyliki Software GPU tests passed.");
    return 0;
}
