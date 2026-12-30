#include "plot_engine.h"
#include <math.h>
#include <limits.h>
static int finite_value(double value){return isfinite(value)!=0;}
const char *ksp_result_name(ksp_result r){switch(r){case KSP_OK:return "ok";case KSP_INVALID_ARGUMENT:return "invalid-argument";case KSP_EMPTY_SERIES:return "empty-series";case KSP_NON_FINITE_VALUE:return "non-finite-value";case KSP_NO_HIT:return "no-hit";default:return "unknown-result";}}
ksp_result ksp_validate_series(const ksp_series *s){size_t i;if(!s||!s->x||!s->y)return KSP_INVALID_ARGUMENT;if(!s->count)return KSP_EMPTY_SERIES;for(i=0;i<s->count;i++)if(!finite_value(s->x[i])||!finite_value(s->y[i]))return KSP_NON_FINITE_VALUE;return KSP_OK;}
ksp_result ksp_auto_bounds(const ksp_series *s,size_t count,ksp_bounds *b){size_t n,i;int init=0;if(!s||!b||!count||count>KSP_MAX_SERIES)return KSP_INVALID_ARGUMENT;for(n=0;n<count;n++){ksp_result q=ksp_validate_series(&s[n]);if(q!=KSP_OK)return q;for(i=0;i<s[n].count;i++){double x=s[n].x[i],y=s[n].y[i];if(!init){b->x_min=b->x_max=x;b->y_min=b->y_max=y;init=1;}else{if(x<b->x_min)b->x_min=x;if(x>b->x_max)b->x_max=x;if(y<b->y_min)b->y_min=y;if(y>b->y_max)b->y_max=y;}}}if(b->x_min==b->x_max){double d=fmax(fabs(b->x_min),1.0)*0.05;b->x_min-=d;b->x_max+=d;}if(b->y_min==b->y_max){double d=fmax(fabs(b->y_min),1.0)*0.05;b->y_min-=d;b->y_max+=d;}if(!finite_value(b->x_min)||!finite_value(b->x_max)||!finite_value(b->y_min)||!finite_value(b->y_max))return KSP_INVALID_ARGUMENT;return KSP_OK;}
ksp_result ksp_map_point(const ksp_bounds *b,const ksp_viewport *v,double x,double y,ksp_pixel *p)
{
    long long drawable_width, drawable_height;
    double x_span, y_span, origin_x, origin_y, px, py;
    if(!b||!v||!p||!finite_value(x)||!finite_value(y)||
       !finite_value(b->x_min)||!finite_value(b->x_max)||
       !finite_value(b->y_min)||!finite_value(b->y_max)||
       b->x_min>=b->x_max||b->y_min>=b->y_max||
       v->width<=0||v->height<=0||v->padding_left<0||
       v->padding_top<0||v->padding_right<0||v->padding_bottom<0)
        return KSP_INVALID_ARGUMENT;
    drawable_width=(long long)v->width-(long long)v->padding_left-(long long)v->padding_right;
    drawable_height=(long long)v->height-(long long)v->padding_top-(long long)v->padding_bottom;
    if(drawable_width<=0||drawable_height<=0||drawable_width>INT_MAX||drawable_height>INT_MAX)
        return KSP_INVALID_ARGUMENT;
    x_span=b->x_max-b->x_min;
    y_span=b->y_max-b->y_min;
    if(!finite_value(x_span)||!finite_value(y_span)||x_span<=0.0||y_span<=0.0)
        return KSP_INVALID_ARGUMENT;
    origin_x=(double)v->left+(double)v->padding_left;
    origin_y=(double)v->top+(double)v->padding_top;
    px=origin_x+((x-b->x_min)/x_span)*(double)drawable_width;
    py=origin_y+(1.0-(y-b->y_min)/y_span)*(double)drawable_height;
    if(!finite_value(px)||!finite_value(py)||px<(double)INT_MIN||px>(double)INT_MAX||
       py<(double)INT_MIN||py>(double)INT_MAX) return KSP_INVALID_ARGUMENT;
    p->x=(int)lround(px);
    p->y=(int)lround(py);
    return KSP_OK;
}

ksp_result ksp_hit_test(const ksp_series *s,size_t count,const ksp_bounds *b,const ksp_viewport *v,int mx,int my,double radius,ksp_hit *hit){size_t n,i;double best;int found=0;if(!s||!b||!v||!hit||!count||count>KSP_MAX_SERIES||!finite_value(radius)||radius<0)return KSP_INVALID_ARGUMENT;best=radius*radius;for(n=0;n<count;n++){ksp_result q=ksp_validate_series(&s[n]);if(q!=KSP_OK)return q;for(i=0;i<s[n].count;i++){ksp_pixel p;double dx,dy,d;q=ksp_map_point(b,v,s[n].x[i],s[n].y[i],&p);if(q!=KSP_OK)return q;dx=(double)p.x-mx;dy=(double)p.y-my;d=dx*dx+dy*dy;if(d<=best&&(!found||d<best)){best=d;hit->series_index=n;hit->point_index=i;hit->distance_squared=d;hit->pixel=p;found=1;}}}return found?KSP_OK:KSP_NO_HIT;}
size_t ksp_nice_ticks(double min,double max,size_t max_ticks,double *ticks,size_t capacity){double raw,power,fraction,nice,step,first;size_t count=0;if(!finite_value(min)||!finite_value(max)||min>=max||max_ticks<2||!ticks||!capacity)return 0;raw=(max-min)/(double)(max_ticks-1);power=pow(10.0,floor(log10(raw)));if(!finite_value(power)||power<=0)return 0;fraction=raw/power;nice=fraction<=1?1:fraction<=2?2:fraction<=5?5:10;step=nice*power;first=ceil(min/step)*step;while(first<=max+step*1e-10&&count<capacity){ticks[count++]=first;first+=step;}return count;}
