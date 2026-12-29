#include "env_follower_912.h"
#include <math.h>
#include <stddef.h>
static m55_ef_912_status_t validate_params(double sr,double a,double r,double th) {
    if (!isfinite(sr) || sr <= 0.0) return M55_EF_912_ERR_INVALID_SAMPLE_RATE;
    if (!isfinite(a) || a < 0.0 || !isfinite(r) || r < 0.0) return M55_EF_912_ERR_INVALID_TIME;
    if (!isfinite(th) || th < 0.0) return M55_EF_912_ERR_INVALID_PARAMETER;
    return M55_EF_912_OK;
}
m55_ef_912_status_t m55_ef_912_init(m55_ef_912_t *ef,double sr,double a,double r,double th) {
    m55_ef_912_status_t st;
    if (ef == NULL) return M55_EF_912_ERR_NULL_POINTER;
    st=validate_params(sr,a,r,th); if(st!=M55_EF_912_OK) return st;
    ef->sample_rate_hz=sr; ef->attack_s=a; ef->release_s=r; ef->threshold=th; ef->env=0.0;
    return M55_EF_912_OK;
}
m55_ef_912_status_t m55_ef_912_reset(m55_ef_912_t *ef) {
    if(ef==NULL) return M55_EF_912_ERR_NULL_POINTER;
    ef->env=0.0; return M55_EF_912_OK;
}
m55_ef_912_status_t m55_ef_912_process_sample(m55_ef_912_t *ef,double x,m55_ef_912_output_t *out) {
    m55_ef_912_status_t st; double rect,tau,new_env;
    if(ef==NULL || out==NULL) return M55_EF_912_ERR_NULL_POINTER;
    st=validate_params(ef->sample_rate_hz,ef->attack_s,ef->release_s,ef->threshold);
    if(st!=M55_EF_912_OK) return st;
    if(!isfinite(x)) return M55_EF_912_ERR_INVALID_INPUT;
    rect=fabs(x); tau=(rect>ef->env)?ef->attack_s:ef->release_s;
    if(tau<=0.0) new_env=rect;
    else { double coeff=exp(-1.0/(tau*ef->sample_rate_hz)); new_env=rect+(ef->env-rect)*coeff; }
    if(!isfinite(new_env)) return M55_EF_912_ERR_NUMERIC_OVERFLOW;
    ef->env=new_env; out->envelope=new_env; out->trigger=(new_env>=ef->threshold)?1:0;
    return M55_EF_912_OK;
}
