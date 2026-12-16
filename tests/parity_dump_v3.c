/* v2-extra's: glide, bend, mix/noiseMix, LFO-vorm/vibrato/tremolo, EXT-ingangen. usage: parity_dump_v3 <scenario 3..5> */
#include "m55_dsp.h"
#include <stdio.h>
static m55_engine_t e;
static void out(int n){ float b[256]; while(n>0){ int k=n<256?n:256; m55_engine_render_f32(&e,b,k); for(int i=0;i<k;i++)printf("%.9g\n",b[i]); n-=k; } }
static void on(int n,int v){ m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=n,.velocity=v}); }
static void off(int n){ m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_OFF,.note=n}); }
int main(int argc,char**argv){ int sc=argv[1][0]-'0'; m55_engine_init(&e,48000);
 m55_patch_t p=e.current_patch; p.poly_mode=false;
 if(sc==3){ p.glide_s=0.1f; }
 if(sc==4){ p.mix[0]=1; p.mix[1]=0.5f; p.mix[2]=0.25f; p.noise_mix=0.5f; p.noise_mode=M55_NOISE_PINK; p.lfo_wave=1; p.lfo_rate_hz=5; p.lfo_pitch=0.3f; p.lfo_amp=0.6f; }
 if(sc==5){ p.cable_count=3;
   p.cables[0]=(m55_cable_t){M55_SRC_EXT1,M55_DST_VCF_CUTOFF,M55_SIG_CV,0.5f,true};
   p.cables[1]=(m55_cable_t){M55_SRC_EXT2,M55_DST_VCO2_1V_OCT,M55_SIG_CV,0.2f,true};
   p.cables[2]=(m55_cable_t){M55_SRC_EXT1,M55_DST_LFO_RATE,M55_SIG_CV,0.5f,true}; p.lfo_wave=3; p.lfo_amp=0.4f; }
 m55_engine_try_set_patch(&e,&p);
 if(sc==5){ m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_EXT,.param_id=0,.value=0.6f}); m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_EXT,.param_id=1,.value=-0.4f}); }
 on(60,100); out(3000);
 if(sc==3||sc==5){ on(67,110); out(1500); m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_BEND,.value=2.0f}); out(3500); }
 else out(5000);
 off(sc==4?60:67); out(4000);
}
