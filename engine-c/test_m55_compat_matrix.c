/* Read-only native-C compatibility matrix probe for the v1.2 registry contract tests. */
#include <stdio.h>
#include "m55_dsp.h"
#define EMIT_ENTRY(src_value, dst_value, sig_value, compatible) do { \
    if (!first) putchar(','); \
    first = 0; \
    printf("\n    {\"src\":%d,\"dst\":%d,\"sig\":%d,\"compat\":%d}", \
           (int)(src_value), (int)(dst_value), (int)(sig_value), (compatible) ? 1 : 0); \
} while (0)
int main(void) {
    int first = 1;
    printf("{\n  \"enum\":{\"src_count\":%d,\"dst_count\":%d,\"sig_count\":%d,\"max_cables\":%d},\n  \"symbols\":{", M55_SRC_COUNT, M55_DST_COUNT, M55_SIG_COUNT, M55_MAX_CABLES);
    printf("\"src_vco1\":%d,\"src_vco2\":%d,\"src_vco3\":%d,\"src_noise\":%d,\"src_vcf\":%d,", M55_SRC_VCO1_OUT, M55_SRC_VCO2_OUT, M55_SRC_VCO3_OUT, M55_SRC_NOISE, M55_SRC_VCF_OUT);
    printf("\"dst_vco1_lin_fm\":%d,\"dst_vco2_lin_fm\":%d,\"dst_vco3_1v_oct\":%d,", M55_DST_VCO1_LIN_FM, M55_DST_VCO2_LIN_FM, M55_DST_VCO3_1V_OCT);
    printf("\"sig_audio\":%d,\"sig_cv\":%d},\n  \"entries\":[", M55_SIG_AUDIO, M55_SIG_CV);
    for (int src=0; src<M55_SRC_COUNT; ++src) for (int dst=0; dst<M55_DST_COUNT; ++dst) for (int sig=0; sig<M55_SIG_COUNT; ++sig) EMIT_ENTRY(src,dst,sig,m55_cable_compatible((uint8_t)src,(uint8_t)dst,(m55_sig_type_t)sig));
    printf("],\n  \"invalid\":["); first=1;
    const int invalid[][3]={{-1,0,M55_SIG_AUDIO},{M55_SRC_COUNT,0,M55_SIG_AUDIO},{255,0,M55_SIG_AUDIO},{0,-1,M55_SIG_AUDIO},{0,M55_DST_COUNT,M55_SIG_AUDIO},{0,255,M55_SIG_AUDIO},{0,0,-1},{0,0,M55_SIG_COUNT},{0,0,M55_SIG_COUNT+1}};
    for(size_t i=0;i<sizeof(invalid)/sizeof(invalid[0]);++i){const int src=invalid[i][0],dst=invalid[i][1],sig=invalid[i][2];const int ok=m55_cable_compatible((uint8_t)src,(uint8_t)dst,(m55_sig_type_t)sig)?1:0;if(!first)putchar(',');first=0;printf("\n    {\"src\":%d,\"dst\":%d,\"sig\":%d,\"compat\":%d}",src,dst,sig,ok);}
    printf("\n  ]\n}\n"); return 0;
}
