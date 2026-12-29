#include "noise_903a.h"
void m55_noise_903a_init(m55_noise_903a_t *n,uint32_t seed){n->state=seed;n->b0=0.0;n->b1=0.0;n->b2=0.0;}
double m55_noise_903a_next_white(m55_noise_903a_t *n){n->state=1664525u*n->state+1013904223u;return ((double)n->state/2147483648.0)-1.0;}
double m55_noise_903a_next_pink(m55_noise_903a_t *n){
 double white=m55_noise_903a_next_white(n);
 n->b0=0.99765*n->b0+white*0.0990460;n->b1=0.96300*n->b1+white*0.2965164;n->b2=0.57000*n->b2+white*1.0526913;
 return (n->b0+n->b1+n->b2+white*0.1848)*0.15;
}
