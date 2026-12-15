#include "audio_effects.h"
#include "eq_coefficients.h"
static int16 history[129];
static Uint16 cursor;
void EffectsReset(void)
{Uint16 i;for(i=0;i<129;i++)history[i]=0;cursor=0;}
int16 EffectsNext(int16 input,Uint16 preset)
{
    Uint16 a,b,k;int32 total=0;
    const int16 *h=EqCoefficients[preset&7];
    /* Same fixed -12dB headroom for all four presets, no per-mode normalize. */
    history[cursor]=input/4;
    a=cursor;b=cursor+1;if(b==129)b=0;
    /* Symmetric 129-tap FIR: 64 paired multiplies and one center multiply. */
    for(k=0;k<64;k++) {
        total+=((int32)history[a]+history[b])*h[k];
        if(a==0)a=128;else a--;
        if(++b==129)b=0;
    }
    total+=(int32)history[a]*h[64];
    if(++cursor==129)cursor=0;
    total>>=13;
    if(total>30000)total=30000;
    if(total< -30000)total= -30000;
    return (int16)total;
}
