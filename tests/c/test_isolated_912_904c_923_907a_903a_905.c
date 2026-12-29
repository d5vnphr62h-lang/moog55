#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "env_follower_912.h"
#include "coupler_904c.h"
#include "filters_923.h"
#include "ffb_907a.h"
#include "noise_903a.h"
#include "reverb_905.h"

int main(void) {
    m55_ef_912_t ef; m55_ef_912_output_t eo;
    m55_cp_904c_t cp; double cy=0.0;
    m55_f923_t f; double lp=0.0,hp=0.0;
    m55_ffb_907a_t bank;
    m55_noise_903a_t noise;
    m55_reverb_905_t rev; double delay[4], ry=0.0;
    int i;

    assert(m55_ef_912_init(&ef,1000.0,0.0,0.01,0.5)==M55_EF_912_OK);
    assert(m55_ef_912_process_sample(&ef,-0.8,&eo)==M55_EF_912_OK);
    assert(fabs(eo.envelope-0.8)<1e-12 && eo.trigger==1);
    assert(m55_ef_912_reset(&ef)==M55_EF_912_OK);

    assert(m55_cp_904c_init(&cp,M55_CP_904C_MODE_BANDPASS)==M55_CP_904C_OK);
    assert(m55_cp_904c_combine(&cp,0.8,0.2,&cy)==M55_CP_904C_OK && fabs(cy-0.2)<1e-12);
    assert(m55_cp_904c_init(&cp,M55_CP_904C_MODE_BANDREJECT)==M55_CP_904C_OK);
    assert(m55_cp_904c_combine(&cp,0.8,0.2,&cy)==M55_CP_904C_OK && fabs(cy-0.5)<1e-12);

    assert(m55_f923_init(&f,48000.0,1000.0,200.0)==M55_F923_OK);
    for(i=0;i<4000;++i){assert(m55_f923_process_lp(&f,1.0,&lp)==M55_F923_OK);assert(m55_f923_process_hp(&f,1.0,&hp)==M55_F923_OK);}
    assert(lp>0.99 && fabs(hp)<0.01);

    assert(m55_ffb_907a_init(&bank,48000.0)==M55_FFB_907A_OK);
    assert(m55_ffb_907a_set_band_gain(&bank,0,0.5)==M55_FFB_907A_OK);
    assert(m55_ffb_907a_set_band_gain(&bank,10,0.5)==M55_FFB_907A_ERR_INVALID_BAND);

    m55_noise_903a_init(&noise,42u);
    { double w1=m55_noise_903a_next_white(&noise); m55_noise_903a_t n2; double w2;
      m55_noise_903a_init(&n2,42u); w2=m55_noise_903a_next_white(&n2); assert(w1==w2 && w1>=-1.0 && w1<=1.0); }

    assert(m55_reverb_905_init(&rev,delay,4,0.5,1.0)==0);
    for(i=0;i<4;++i){assert(m55_reverb_905_process_sample(&rev,i==0?1.0:0.0,&ry)==0);assert(ry==0.0);}
    assert(m55_reverb_905_process_sample(&rev,0.0,&ry)==0 && fabs(ry-1.0)<1e-12);

    puts("PASS: isolated C smoke/regression tests for 912, 904C, 923, 907A, 903A, 905");
    return 0;
}
