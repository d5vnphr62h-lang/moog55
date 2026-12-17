#include "m55_911.h"
#include "m55_902.h"
#include "m55_984.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
int main(void){
 const float sr=1000.0f;
 m55_911_t eg; m55_902_t vca; m55_984_t mixer;
 const m55_911_params_t p={0.0f,0.010f,0.010f,0.5f,0.020f};
 float sources[M55_984_INPUTS]={0.2f,0.3f,0.0f,0.0f};
 m55_911_init(&eg,sr); m55_902_init(&vca,M55_902_LINEAR); m55_984_init(&mixer);
 /* Two independent envelope lanes are the intended per-voice arrangement. */
 m55_911_t filter_eg; m55_911_init(&filter_eg,sr);
 for(int i=0;i<12;i++){
   float amp=m55_911_process(&eg,&p,true,(i==0));
   float filter=m55_911_process(&filter_eg,&p,true,(i==0));
   assert(isfinite(amp)&&isfinite(filter));
   sources[0]=m55_902_process_sample(&vca,0.8f,amp);
   sources[1]=0.3f*filter;
   float out=m55_984_process_sample(&mixer,sources);
   assert(isfinite(out));
   if(i==0) assert(fabsf(out - 0.11f) < 1.0e-5f);
 }
 /* Falling gate enters final decay; independent lanes remain independent. */
 (void)m55_911_process(&eg,&p,false,false);
 (void)m55_911_process(&filter_eg,&p,true,false);
 assert(m55_911_stage(&eg)==M55_911_FINAL_DECAY);
 assert(m55_911_stage(&filter_eg)!=M55_911_FINAL_DECAY);
 puts("PASS: 911 -> 902 -> 984 signal-chain integration");
 return 0;
}
