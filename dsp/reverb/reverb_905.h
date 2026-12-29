#ifndef M55_DSP_REVERB_REVERB_905_H
#define M55_DSP_REVERB_REVERB_905_H
#ifdef __cplusplus
extern "C" {
#endif
typedef struct m55_reverb_905 { double *buffer; int length; int idx; double feedback; double mix; } m55_reverb_905_t;
int m55_reverb_905_init(m55_reverb_905_t*,double*,int,double,double);
int m55_reverb_905_process_sample(m55_reverb_905_t*,double,double*);
#ifdef __cplusplus
}
#endif
#endif
