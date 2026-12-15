#ifndef APP_CONTROLS_H
#define APP_CONTROLS_H
#include "music_player.h"
extern volatile Uint16 AppMode,SongNumber,KeyMode,EffectMode,PlaybackRun;
void AppInit(void);
void AppHandleKeys(Uint16 mask,Uint16 ghost);
#endif
