#include "m55_dsp.h"
#include <stdio.h>
static void on(m55_engine_t*e,int n){m55_engine_push_event(e,(m55_event_t){.type=M55_EVT_NOTE_ON,.note=n,.velocity=100});float b[1];m55_engine_render_f32(e,b,1);}
static void off(m55_engine_t*e,int n){m55_engine_push_event(e,(m55_event_t){.type=M55_EVT_NOTE_OFF,.note=n});float b[1];m55_engine_render_f32(e,b,1);}
int main(void){ m55_engine_t e; m55_engine_init(&e,48000); m55_patch_t p=e.current_patch; p.poly_mode=true; p.env_release_s=2.0f; m55_engine_try_set_patch(&e,&p);float b[1];m55_engine_render_f32(&e,b,1);
 for(int n=50;n<58;n++) on(&e,n);          /* 8 held voices: ages 1..8 */
 off(&e,57);                                /* newest voice (idx7) enters long release */
 on(&e,90);                                 /* 9th note: who gets stolen? */
 for(int i=0;i<8;i++) printf("voice%d note=%d gate=%d stage=%d\n",i,e.voices[i].active_note,e.voices[i].gate,e.voices[i].env_stage);
 /* click check: stolen voice env_level jump */
}
