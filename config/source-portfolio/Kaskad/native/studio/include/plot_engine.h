#ifndef KASKAD_STUDIO_PLOT_ENGINE_H
#define KASKAD_STUDIO_PLOT_ENGINE_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
#define KSP_MAX_SERIES 32u
#define KSP_LABEL_CAP 96u
typedef enum ksp_result { KSP_OK=0, KSP_INVALID_ARGUMENT, KSP_EMPTY_SERIES, KSP_NON_FINITE_VALUE, KSP_NO_HIT } ksp_result;
typedef struct ksp_series { const double *x; const double *y; size_t count; unsigned int rgba; char label[KSP_LABEL_CAP]; } ksp_series;
typedef struct ksp_bounds { double x_min,x_max,y_min,y_max; } ksp_bounds;
typedef struct ksp_viewport { int left,top,width,height,padding_left,padding_top,padding_right,padding_bottom; } ksp_viewport;
typedef struct ksp_pixel { int x,y; } ksp_pixel;
typedef struct ksp_hit { size_t series_index,point_index; double distance_squared; ksp_pixel pixel; } ksp_hit;
const char *ksp_result_name(ksp_result result);
ksp_result ksp_validate_series(const ksp_series *series);
ksp_result ksp_auto_bounds(const ksp_series *series,size_t series_count,ksp_bounds *bounds);
ksp_result ksp_map_point(const ksp_bounds *bounds,const ksp_viewport *viewport,double x,double y,ksp_pixel *pixel);
ksp_result ksp_hit_test(const ksp_series *series,size_t series_count,const ksp_bounds *bounds,const ksp_viewport *viewport,int mouse_x,int mouse_y,double radius_pixels,ksp_hit *hit);
size_t ksp_nice_ticks(double minimum,double maximum,size_t maximum_ticks,double *ticks,size_t capacity);
#ifdef __cplusplus
}
#endif
#endif
