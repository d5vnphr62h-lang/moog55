#include "m55_dsp.h"
#include <stdio.h>
#include <math.h>
/* Measure internal filter-state saturation: run max cutoff, various resonance, impulse+noise input */
int main(void){
  float rates[]={22050,32000,44100,48000,96000};
  float res[]={0.0f,0.5f,0.9f,0.96f};
  float cuts[]={1000,8000,18000};
  for(int r=0;r<5;r++)for(int q=0;q<4;q++)for(int c=0;c<3;c++){
    m55_engine_t e; m55_engine_init(&e,rates[r]);
    m55_patch_t p=e.current_patch; p.poly_mode=false; p.cable_count=0;
    p.vcf_cutoff_hz=cuts[c]; p.vcf_resonance=res[q]; p.env_sustain=1; p.env_attack_s=0.001f; p.vco_wave[0]=M55_WAVE_SAW;p.vco_wave[1]=M55_WAVE_SAW;p.vco_wave[2]=M55_WAVE_SAW;
    m55_engine_try_set_patch(&e,&p); float b[64]; m55_engine_render_f32(&e,b,1);
    m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=60,.velocity=127});
    int sat=0,tot=0; double maxs=0;
    for(int i=0;i<200;i++){ m55_engine_render_f32(&e,b,64);
      for(int k=0;k<4;k++){
#ifdef M55_ENGINE_V2
      float s=fabsf(e.voices[0].vcf.stage[k]);
#else
      float s=fabsf(e.voices[0].vcf_s[k]);
#endif
      if(s>maxs)maxs=s; if(s>=1.999f)sat++; tot++; } }
    printf("fs=%6.0f cut=%5.0f res=%.2f  max|state|=%.3f  clamp-hits=%d/%d %s\n",rates[r],cuts[c],res[q],maxs,sat,tot, sat? "<-- SATURATED":"");
  }
}
