#include "coupler_904c.h"
#include <math.h>
#include <stddef.h>
static int is_valid_mode(m55_cp_904c_mode_t mode){return mode==M55_CP_904C_MODE_BANDPASS||mode==M55_CP_904C_MODE_BANDREJECT;}
m55_cp_904c_status_t m55_cp_904c_init(m55_cp_904c_t *cp,m55_cp_904c_mode_t mode){
 if(cp==NULL)return M55_CP_904C_ERR_NULL_POINTER;
 if(!is_valid_mode(mode))return M55_CP_904C_ERR_INVALID_MODE;
 cp->mode=mode;return M55_CP_904C_OK;
}
m55_cp_904c_status_t m55_cp_904c_combine(const m55_cp_904c_t *cp,double y_lp,double y_hp,double *out_y){
 double y;
 if(cp==NULL||out_y==NULL)return M55_CP_904C_ERR_NULL_POINTER;
 if(!is_valid_mode(cp->mode))return M55_CP_904C_ERR_INVALID_MODE;
 if(!isfinite(y_lp)||!isfinite(y_hp))return M55_CP_904C_ERR_INVALID_INPUT;
 if(cp->mode==M55_CP_904C_MODE_BANDPASS)y=y_hp;else y=0.5*(y_lp+y_hp);
 if(!isfinite(y))return M55_CP_904C_ERR_NUMERIC_OVERFLOW;
 *out_y=y;return M55_CP_904C_OK;
}
