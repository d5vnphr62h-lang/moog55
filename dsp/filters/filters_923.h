#ifndef M55_DSP_FILTERS_FILTERS_923_H
#define M55_DSP_FILTERS_FILTERS_923_H
#ifdef __cplusplus
extern "C" {
#endif
typedef enum m55_f923_status { M55_F923_OK=0, M55_F923_ERR_INVALID_SAMPLE_RATE=1, M55_F923_ERR_INVALID_CUTOFF=2, M55_F923_ERR_INVALID_INPUT=3, M55_F923_ERR_NULL_POINTER=4 } m55_f923_status_t;
typedef struct m55_f923 { double sample_rate_hz,lp_cutoff_hz,hp_cutoff_hz,lp_state,hp_lp_state; } m55_f923_t;
m55_f923_status_t m55_f923_init(m55_f923_t*,double,double,double);
m55_f923_status_t m55_f923_process_lp(m55_f923_t*,double,double*);
m55_f923_status_t m55_f923_process_hp(m55_f923_t*,double,double*);
#ifdef __cplusplus
}
#endif
#endif
