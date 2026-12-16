#include "m55_dsp.h"
#include <stdio.h>
int main(int argc,char**argv){ int sc=argv[1][0]-'0'; m55_engine_t e; m55_engine_init(&e,48000); e.calibrated = (argc>2 && argv[2][0]=='1');
 m55_patch_t p=e.current_patch; p.poly_mode=false;
 if(sc==1){ p.cable_count=3;
   p.cables[0]=(m55_cable_t){M55_SRC_EG1_OUT,M55_DST_VCF_CUTOFF,M55_SIG_CV,0.45f,true};
   p.cables[1]=(m55_cable_t){M55_SRC_LFO_OUT,M55_DST_VCA_GAIN,M55_SIG_CV,0.3f,true};
   p.cables[2]=(m55_cable_t){M55_SRC_VCO1_OUT,M55_DST_LFO_RATE,M55_SIG_CV,0.5f,true};
   p.vco_wave[0]=M55_WAVE_RECT; p.vco_pw[0]=0.3f; p.vcf_resonance=0.7f; }
 if(sc==2){ p.cable_count=2; p.vco_wave[1]=M55_WAVE_SAW; p.noise_mode=M55_NOISE_PINK;
   p.cables[0]=(m55_cable_t){M55_SRC_VCO2_OUT,M55_DST_VCO1_LIN_FM,M55_SIG_AUDIO,0.8f,true};
   p.cables[1]=(m55_cable_t){M55_SRC_NOISE,M55_DST_VCF_CUTOFF,M55_SIG_AUDIO,0.2f,true}; p.vco_fm_index[0]=1.0f; }
 m55_engine_try_set_patch(&e,&p);
 m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=60,.velocity=100});
 float b[256]; int N=12000;
 for(int i=0;i<N;i+=256){ int n=N-i<256?N-i:256;
   if(i<=6000 && 6000<i+n){ m55_engine_render_f32(&e,b,6000-i); for(int k=0;k<6000-i;k++)printf("%.9g\n",b[k]);
     m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_OFF,.note=60});
     m55_engine_render_f32(&e,b,n-(6000-i)); for(int k=0;k<n-(6000-i);k++)printf("%.9g\n",b[k]); }
   else { m55_engine_render_f32(&e,b,n); for(int k=0;k<n;k++)printf("%.9g\n",b[k]); } } }
