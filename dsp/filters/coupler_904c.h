#ifndef M55_DSP_FILTERS_COUPLER_904C_H
#define M55_DSP_FILTERS_COUPLER_904C_H
#ifdef __cplusplus
extern "C" {
#endif
typedef enum m55_cp_904c_status { M55_CP_904C_OK=0, M55_CP_904C_ERR_INVALID_MODE=1, M55_CP_904C_ERR_INVALID_INPUT=2, M55_CP_904C_ERR_NULL_POINTER=3, M55_CP_904C_ERR_NUMERIC_OVERFLOW=4 } m55_cp_904c_status_t;
typedef enum m55_cp_904c_mode { M55_CP_904C_MODE_BANDPASS=0, M55_CP_904C_MODE_BANDREJECT=1 } m55_cp_904c_mode_t;
typedef struct m55_cp_904c { m55_cp_904c_mode_t mode; } m55_cp_904c_t;
m55_cp_904c_status_t m55_cp_904c_init(m55_cp_904c_t*,m55_cp_904c_mode_t);
m55_cp_904c_status_t m55_cp_904c_combine(const m55_cp_904c_t*,double,double,double*);
#ifdef __cplusplus
}
#endif
#endif
