#ifndef M55_DSP_FILTERS_FFB_907A_H
#define M55_DSP_FILTERS_FFB_907A_H
#ifdef __cplusplus
extern "C" {
#endif
#define M55_FFB_907A_NUM_BANDS 10
typedef enum m55_ffb_907a_status { M55_FFB_907A_OK=0,M55_FFB_907A_ERR_INVALID_SAMPLE_RATE=1,M55_FFB_907A_ERR_INVALID_BAND=2,M55_FFB_907A_ERR_INVALID_PARAMETER=3,M55_FFB_907A_ERR_INVALID_INPUT=4,M55_FFB_907A_ERR_NULL_POINTER=5 } m55_ffb_907a_status_t;
typedef struct m55_ffb_907a { double sample_rate_hz; double gains[M55_FFB_907A_NUM_BANDS]; } m55_ffb_907a_t;
m55_ffb_907a_status_t m55_ffb_907a_init(m55_ffb_907a_t*,double);
m55_ffb_907a_status_t m55_ffb_907a_set_band_gain(m55_ffb_907a_t*,int,double);
#ifdef __cplusplus
}
#endif
#endif
