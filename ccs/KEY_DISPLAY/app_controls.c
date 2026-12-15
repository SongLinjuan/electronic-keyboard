#include "app_controls.h"
volatile Uint16 AppMode=0,SongNumber=0,KeyMode=0,EffectMode=0,PlaybackRun=0;
static Uint16 lastKeys,manualKey,restart;
static void publish(void)
{AudioControl=SongNumber|(AppMode<<2)|(PlaybackRun<<3)|(KeyMode<<4)|(EffectMode<<7)|(restart<<10);}
void AppInit(void)
{AppMode=0;SongNumber=0;KeyMode=0;EffectMode=0;PlaybackRun=0;lastKeys=0;manualKey=0;restart=0;publish();}
void AppHandleKeys(Uint16 mask,Uint16 ghost)
{
    Uint16 edges;
    if(ghost){lastKeys=0;return;}
    edges=mask&~lastKeys;lastKeys=mask;
    if(edges&256U) {
        if(!AppMode){manualKey=KeyMode;AppMode=1;KeyMode=Songs[SongNumber].key;PlaybackRun=1;restart^=1;}
        else {AppMode=0;PlaybackRun=0;KeyMode=manualKey;}
        publish();return;
    }
    if(edges&128U){KeyMode=(KeyMode+1)%7;if(!AppMode)manualKey=KeyMode;}
    if(AppMode) {
        if(edges&3U) {
            if(edges&2U)SongNumber=(SongNumber+1)%4;else SongNumber=(SongNumber+3)%4;
            KeyMode=Songs[SongNumber].key;PlaybackRun=1;restart^=1;
        } else if(edges&4U) {
            if(MusicFinished){restart^=1;PlaybackRun=1;}
            else PlaybackRun^=1;
        } else if(edges&8U){
        PlaybackRun=0;
        SongNumber=0;
        KeyMode=Songs[SongNumber].key;
        restart^=1;
    }
        else if(edges&32U){PlaybackRun=1;restart^=1;}
        if(edges&16U)EffectMode=(EffectMode+1)%8;
    }
    publish();
}
