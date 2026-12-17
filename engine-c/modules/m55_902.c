#include "m55_902.h"
#include <math.h>
void m55_902_init(m55_902_t *vca, m55_902_response_t response) {
 if(!vca) return;
 vca->gain=1.0f; vca->control=1.0f; vca->floor_gain=0.0001f;
 vca->response=(response==M55_902_EXPONENTIAL)?M55_902_EXPONENTIAL:M55_902_LINEAR;
}
void m55_902_set_control(m55_902_t *vca,float control) {
 if(!vca) return;
 if(!isfinite(control)) control=0.0f;
 vca->control=control<0.0f?0.0f:(control>1.0f?1.0f:control);
}
void m55_902_set_response(m55_902_t *vca,m55_902_response_t response) {
 if(!vca) return;
 vca->response=(response==M55_902_EXPONENTIAL)?M55_902_EXPONENTIAL:M55_902_LINEAR;
}
float m55_902_process_sample(m55_902_t *vca,float input,float envelope) {
 if(!vca || !isfinite(input)) return 0.0f;
 if(!isfinite(envelope)) envelope=0.0f;
 if(envelope<0.0f) envelope=0.0f;
 if(envelope>1.0f) envelope=1.0f;
 float control=vca->control;
 if(!isfinite(control)) control=0.0f;
 if(control<0.0f) control=0.0f;
 if(control>1.0f) control=1.0f;
 float gain;
 if(vca->response==M55_902_EXPONENTIAL) {
   float floor_gain=isfinite(vca->floor_gain)?vca->floor_gain:0.0001f;
   if(floor_gain<0.000001f) floor_gain=0.000001f;
   if(floor_gain>0.1f) floor_gain=0.1f;
   gain=floor_gain+(1.0f-floor_gain)*envelope*envelope;
 } else {
   gain=envelope;
 }
 gain*=control;
 vca->gain=gain;
 return input*gain;
}
