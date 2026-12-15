#include <stdio.h>
#include <stdlib.h>
#include "../app_controls.h"
#include "../audio_effects.h"
static void check(int ok,const char *s)
{if(!ok){fprintf(stderr,"FAIL: %s\n",s);exit(1);}}
static void advance(unsigned n)
{while(n--)AudioEngineNext();}
static void press(Uint16 mask)
{AppHandleKeys(0,0);AppHandleKeys(mask,0);AppHandleKeys(0,0);}
int main(void)
{
    Uint32 counts[4]={4860000UL,3675789UL,5120000UL,7355676UL};
    Uint16 events[4]={148,185,177,121},song,i,initial;
    Uint32 n,saved;int16 sample;FILE *f;
    check(sizeof(Uint32)==4,"32-bit host widths");
    for(song=0;song<4;song++) {
        check(Songs[song].count==events[song],"CSV event counts");
        MusicReset(song);
        for(n=0;n<counts[song];n++) {
            sample=MusicNext(song,Songs[song].key);
            check(!MusicFinished,"no early completion");
            check(abs(sample)<16000,"dry PCM bounded");
        }
        check(MusicSampleCount==counts[song],"exact score sample count");
        MusicNext(song,Songs[song].key);
        check(MusicFinished && MusicEventIndex==events[song],"end of score");
    }
    EffectsReset();
    for(i=0;i<260;i++) {
        sample=EffectsNext(i==0?8192:0,0);
        check(sample==(i==64?2048:0),"flat FIR is exact delay64 with fixed headroom");
    }
    AudioEngineInit();AppInit();
    for(i=0;i<7;i++)press(128);
    check(KeyMode==0 && !AppMode,"key increment wraps without changing app");
    press(256);advance(2000);
    check(AppMode && PlaybackRun && MusicSampleCount>0,"enter playback");
    press(4);advance(1000);saved=MusicSampleCount;advance(1000);
    check(MusicSampleCount==saved && !PlaybackRun,"paused position stable");
    press(4);advance(1000);check(MusicSampleCount>saved,"resume");
    press(2);advance(1000);check(SongNumber==1 && KeyMode==Songs[1].key && MusicEventIndex==1,"next song resets position and key");
    initial=EffectMode;press(16);advance(1000);check(EffectMode==(initial+1)%4,"effect change");
    press(8);advance(1000);check(!PlaybackRun && MusicSampleCount==0,"stop resets and stays silent");
    press(32);advance(1000);check(PlaybackRun && MusicSampleCount>0,"restart");
    press(256);advance(1000);check(!AppMode && KeyMode==0,"return manual restores key");
    AppHandleKeys(256,1);check(!AppMode,"ambiguous keyboard cannot switch mode");
    /* Actual C reference: same dry synthesized song processed by all four FIRs. */
    for(song=0;song<4;song++) {
        char path[100];sprintf(path,"validation/task3_dahai_eq%u.pcm",song);
        f=fopen(path,"wb");check(f!=NULL,"open reference PCM");
        MusicReset(0);EffectsReset();
        for(n=0;n<576000UL;n++) {
            sample=EffectsNext(MusicNext(0,Songs[0].key),song);
            fwrite(&sample,2,1,f);
        }
        fclose(f);
    }
    printf("PASS: four complete scores exact sample totals; transport, pause, restart, key wrap, mode toggle, flat FIR delay and four C audio references.\n");
    return 0;
}
