#ifndef PIANO_AUDIO_H
#define PIANO_AUDIO_H
#include "DSP2833x_Device.h"
#define PIANO_FS 48000UL
#ifndef PIANO_USE_HARMONICS
#define PIANO_USE_HARMONICS 1
#endif
/* Atomic mailbox: bits0..6=degree mask, bits7..9=mode 0..6. */
extern volatile Uint16 PianoCommand;
extern volatile Uint16 AudioVoiceCount;
void PianoAudioInit(void);
int16 PianoAudioNext(void);
int16 PianoWaveAt(Uint32 phase);
#endif
