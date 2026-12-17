#ifndef M55_984_H
#define M55_984_H
#ifdef __cplusplus
extern "C" {
#endif
/* Four-input 984 summing stage. Inputs are already scaled by channel levels. */
float m55_984_process_sample(float in1, float in2, float in3, float in4);
#ifdef __cplusplus
}
#endif
#endif
