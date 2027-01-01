#include "plot_engine.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <float.h>
#include <stdio.h>
int main(void){const double x[]={0,1,2,3},y[]={-1,2,4,1};const ksp_series s={x,y,4u,0xFFE600FFu,"sample"};ksp_bounds b;ksp_viewport v={0,0,640,420,48,16,18,38};ksp_pixel p;ksp_hit h;double ticks[16];size_t n;assert(ksp_validate_series(&s)==KSP_OK);assert(ksp_auto_bounds(&s,1u,&b)==KSP_OK);assert(b.x_min==0&&b.x_max==3&&b.y_min==-1&&b.y_max==4);assert(ksp_map_point(&b,&v,0,-1,&p)==KSP_OK&&p.x==48&&p.y==382);assert(ksp_map_point(&b,&v,3,4,&p)==KSP_OK&&p.x==622&&p.y==16);assert(ksp_hit_test(&s,1,&b,&v,431,16,3,&h)==KSP_OK&&h.point_index==2);{const double sx[]={5,5},sy[]={7,7};const ksp_series flat={sx,sy,2,0,"flat"};assert(ksp_auto_bounds(&flat,1,&b)==KSP_OK&&b.x_min<5&&b.x_max>5&&b.y_min<7&&b.y_max>7);}{const double bad[]={1,NAN};const ksp_series invalid={x,bad,2,0,"bad"};assert(ksp_validate_series(&invalid)==KSP_NON_FINITE_VALUE);}{const double extreme[]={DBL_MAX,DBL_MAX};const ksp_series flat_max={extreme,extreme,2,0,"max"};assert(ksp_auto_bounds(&flat_max,1,&b)==KSP_INVALID_ARGUMENT);}
n=ksp_nice_ticks(-1,9,6,ticks,16);assert(n>=3&&n<=6&&ticks[0]>=-1&&ticks[n-1]<=9);puts("Kaskad Plot Engine tests: PASS");return 0;}
