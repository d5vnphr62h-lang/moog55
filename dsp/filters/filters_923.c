#include "filters_923.h"
#include <math.h>
#include <stddef.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
m55_f923_status_t m55_f923_init(m55_f923_t *f,double sr,double lp_fc,double hp_fc){
 if(f==NULL)return M55_F923_ERR_NULL_POINTER;
 if(!isfinite(sr)||sr<=0.0)return M55_F923_ERR_INVALID_SAMPLE_RATE;
 if(!isfinite(lp_fc)||lp_fc<=0.0||lp_fc>=0.5*sr||!isfinite(hp_fc)||hp_fc<=0.0||hp_fc>=0.5*sr)return M55_F923_ERR_INVALID_CUTOFF;
 f->sample_rate_hz=sr;f->lp_cutoff_hz=lp_fc;f->hp_cutoff_hz=hp_fc;f->lp_state=0.0;f->hp_lp_state=0.0;return M55_F923_OK;
}
m55_f923_status_t m55_f923_process_lp(m55_f923_t *f,double x,double *out_y){
 double alpha;if(f==NULL||out_y==NULL)return M55_F923_ERR_NULL_POINTER;if(!isfinite(x))return M55_F923_ERR_INVALID_INPUT;
 alpha=exp(-2.0*M_PI*f->lp_cutoff_hz/f->sample_rate_hz);f->lp_state=(1.0-alpha)*x+alpha*f->lp_state;*out_y=f->lp_state;return M55_F923_OK;
}
m55_f923_status_t m55_f923_process_hp(m55_f923_t *f,double x,double *out_y){
 double alpha;if(f==NULL||out_y==NULL)return M55_F923_ERR_NULL_POINTER;if(!isfinite(x))return M55_F923_ERR_INVALID_INPUT;
 alpha=exp(-2.0*M_PI*f->hp_cutoff_hz/f->sample_rate_hz);f->hp_lp_state=(1.0-alpha)*x+alpha*f->hp_lp_state;*out_y=x-f->hp_lp_state;return M55_F923_OK;
}
