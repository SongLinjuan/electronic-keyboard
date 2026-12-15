#ifndef MUSIC_PLAYER_H
#define MUSIC_PLAYER_H
#include "piano_audio.h"
typedef struct {int16 semitone;Uint16 ticks,tie;} SongEvent;
typedef struct {
    const SongEvent *events;
    Uint16 count,bpm,key;
    const char *name;
} SongDefinition;
extern const SongDefinition Songs[4];
/* Atomic control: song[1:0], auto[2], run[3], key[6:4], EQ[9:7], restart[10]. */
extern volatile Uint16 AudioControl;
extern volatile Uint16 MusicEventIndex,MusicFinished,MusicMidi;
extern volatile Uint32 MusicSampleCount;
void AudioEngineInit(void);
int16 AudioEngineNext(void);
void MusicReset(Uint16 song);
int16 MusicNext(Uint16 song,Uint16 key);
#endif
