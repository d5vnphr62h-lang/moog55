#include "m55_902.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
static int near(float a,float b){return fabsf(a-b)<1.0e-5f;}
int main(void){
 m55_902_t v;
 m55_902_init(&v,M55_902_LINEAR);
 assert(near(m55_902_process_sample(&v,0.8f,0.5f),0.4f));
 m55_902_set_control(&v,0.25f);
 assert(near(m55_902_process_sample(&v,0.8f,0.5f),0.1f));
 m55_902_set_response(&v,M55_902_EXPONENTIAL);
 assert(near(m55_902_process_sample(&v,1.0f,0.5f),0.06251875f));
 assert(near(m55_902_process_sample(&v,1.0f,0.0f),0.000025f));
 assert(near(m55_902_process_sample(&v,1.0f,1.0f),0.25f));
 assert(near(m55_902_process_sample(&v,NAN,1.0f),0.0f));
 m55_902_set_control(&v,NAN);
 assert(near(m55_902_process_sample(&v,1.0f,1.0f),0.0f));
 puts("PASS: M55 902 VCA tests"); return 0;
}
