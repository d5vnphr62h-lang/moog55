#define _POSIX_C_SOURCE 199309L
/* POSIX-dependent host benchmark (clock_gettime / CLOCK_MONOTONIC); not pure ISO C11. */
#include "m55_dsp.h"
#include <stdio.h>
#include <time.h>
int main(void){ m55_engine_t e; m55_engine_init(&e,48000); m55_patch_t p=e.current_patch; p.poly_mode=true; m55_engine_try_set_patch(&e,&p);
 for(int n=0;n<8;n++) m55_engine_push_event(&e,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=48+n*3,.velocity=100});
 static float b[4800]; struct timespec a,c; clock_gettime(CLOCK_MONOTONIC,&a);
 for(int i=0;i<100;i++) m55_engine_render_f32(&e,b,4800);
 clock_gettime(CLOCK_MONOTONIC,&c); double s=(c.tv_sec-a.tv_sec)+(c.tv_nsec-a.tv_nsec)*1e-9;
 printf("10 s of audio in %.3f s  -> %.1fx realtime, %.2f%% of one host core, sizeof(patch)=%zu sizeof(engine)=%zu\n",s,10.0/s,s*10.0,sizeof(m55_patch_t),sizeof(m55_engine_t)); }
