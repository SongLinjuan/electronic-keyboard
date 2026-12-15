#include "piano_audio.h"
#include "piano_tables.h"
volatile Uint16 PianoCommand=0,AudioVoiceCount=0;
enum { ENV_IDLE, ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE };
typedef struct {
    Uint16 active,pending,stage;
    Uint32 phase,increment;
    int32 envelope;
} Voice;
static Voice voices[3];
static Uint16 seen;
#define ENV_PEAK 32767L
#define ENV_SUSTAIN_LEVEL 22937L
#define ATTACK_STEP 137L
#define DECAY_STEP 7L
#define RELEASE_STEP 69L
void PianoAudioInit(void)
{
    Uint16 i;
    PianoCommand=0;AudioVoiceCount=0;seen=0;
    for(i=0;i<3;i++) {
        voices[i].active=0;voices[i].pending=0;voices[i].stage=ENV_IDLE;
        voices[i].phase=0;voices[i].increment=0;voices[i].envelope=0;
    }
}
static int16 lookup(Uint32 p)
{
    Uint16 i=(Uint16)(p>>24),frac=(Uint16)((p>>16)&255UL);
    int32 a=PianoSine[i],d=(int32)PianoSine[i+1]-a;
    return (int16)(a+((d*(int32)frac)>>8));
}
int16 PianoWaveAt(Uint32 phase)
{
    int32 value=0;Uint16 k;
#if PIANO_USE_HARMONICS
    for(k=1;k<=6;k++)value+=((int32)lookup(phase*(Uint32)k)*PianoWeights[k-1])>>15;
#else
    value=lookup(phase);
#endif
    return (int16)value;
}
static void updateTargets(Uint16 command)
{
    Uint16 wanted[3]={0,0,0},count=0,mode=(command>>7)&7;
    Uint16 i,j,d,found;
    if(mode<7)for(d=0;d<7 && count<3;d++)
        if(command&(1U<<d))wanted[count++]=mode*7+d+1;
    for(i=0;i<3;i++) {
        found=0;
        for(j=0;j<count;j++)if(voices[i].pending==wanted[j])found=1;
        if(!found) {
            voices[i].pending=0;
            if(voices[i].active)voices[i].stage=ENV_RELEASE;
        }
    }
    for(j=0;j<count;j++) {
        found=0;
        for(i=0;i<3;i++)if(voices[i].pending==wanted[j])found=1;
        if(found)continue;
        /* Prefer idle slots. Reused tails finish releasing before new attack. */
        for(i=0;i<3;i++)if(!voices[i].pending && !voices[i].active)break;
        if(i==3)for(i=0;i<3;i++)if(!voices[i].pending)break;
        if(i<3)voices[i].pending=wanted[j];
    }
}
int16 PianoAudioNext(void)
{
    Uint16 cmd=PianoCommand,i,activeCount=0;
    int32 mix=0,value;
    Voice *v;
    if(cmd!=seen){seen=cmd;updateTargets(cmd);}
    for(i=0;i<3;i++) {
        v=&voices[i];
        if(v->stage==ENV_IDLE && v->pending) {
            v->active=v->pending;v->increment=PianoPhaseInc[v->active-1];
            v->phase=0;v->envelope=0;v->stage=ENV_ATTACK;
        }
        switch(v->stage) {
        case ENV_ATTACK:
            v->envelope+=ATTACK_STEP;
            if(v->envelope>=ENV_PEAK){v->envelope=ENV_PEAK;v->stage=ENV_DECAY;}
            break;
        case ENV_DECAY:
            v->envelope-=DECAY_STEP;
            if(v->envelope<=ENV_SUSTAIN_LEVEL){v->envelope=ENV_SUSTAIN_LEVEL;v->stage=ENV_SUSTAIN;}
            break;
        case ENV_RELEASE:
            v->envelope-=RELEASE_STEP;
            if(v->envelope<=0){v->envelope=0;v->active=0;v->stage=ENV_IDLE;}
            break;
        default:break;
        }
        if(!v->active || !v->envelope)continue;
        activeCount++;value=0;
        value=PianoWaveAt(v->phase);
        v->phase+=v->increment;
        mix+=(value*v->envelope)>>15;
    }
    AudioVoiceCount=activeCount;
    /* Fixed gain 1/2: three 16000-peak sines still fit PCM16. */
    mix/=2;
    if(mix>30000)mix=30000;
    if(mix< -30000)mix= -30000;
    return (int16)mix;
}
