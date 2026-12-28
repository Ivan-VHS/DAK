#include "mora_window_constraints.h"

#include <assert.h>
#include <stdint.h>

int main(void)
{
    assert(dak_mora_window_clamp_dimension(800, 640u, 320u, 16384u) == 800u);
    assert(dak_mora_window_clamp_dimension(0, 640u, 320u, 16384u) == 640u);
    assert(dak_mora_window_clamp_dimension(-1, 640u, 320u, 16384u) == 640u);
    assert(dak_mora_window_clamp_dimension(100, 640u, 320u, 16384u) == 320u);
    assert(dak_mora_window_clamp_dimension(20000, 640u, 320u, 16384u) == 16384u);
    assert(dak_mora_window_clamp_dimension(200, 200u, 200u, 16384u) == 200u);
    assert(dak_mora_window_clamp_dimension(200, 200u, 201u, 16384u) == 201u);
    assert(dak_mora_window_clamp_dimension(200, 200u, 400u, 300u) == 0u);
    assert(dak_mora_window_clamp_dimension(200, UINT32_MAX, 400u, 800u) == 800u);
    return 0;
}
