#include "music_player.h"
#include "audio_effects.h"
#include "song_data.h"
volatile Uint16 AudioControl=0,MusicEventIndex=0,MusicFinished=0,MusicMidi=0;
volatile Uint32 MusicSampleCount=0;
static Uint16 selected,index,loaded,previousTie;
static Uint32 left,duration,remainder,phase;
static int32 envelope;
static Uint16 envStage;
static const Uint16 roots[7]={0,2,4,5,7,9,11};
void MusicReset(Uint16 song)
{
    selected=song&3;index=0;loaded=0;previousTie=0;
    left=0;duration=0;remainder=Songs[selected].bpm/2;
    phase=0;envelope=0;envStage=0;
    MusicEventIndex=0;MusicFinished=0;MusicMidi=0;MusicSampleCount=0;
}
int16 MusicNext(Uint16 song,Uint16 key)
{
    const SongDefinition *s=&Songs[song&3];
    const SongEvent *event;
    Uint16 midi;int16 output=0;Uint32 release;
    if(MusicFinished)return 0;
    if(!left) {
        if(loaded)
        {previousTie=s->events[index].tie;
        index++;
        if(index>=s->count)
        {
            MusicEventIndex=s->count;
            MusicFinished=1;
            MusicMidi=0;
            envelope=0;
            envStage=0;
            return 0;
        }
        }
        loaded=1;MusicEventIndex=index+1;
        duration=((Uint32)s->events[index].ticks*30000UL+remainder)/s->bpm;
        remainder=((Uint32)s->events[index].ticks*30000UL+remainder)%s->bpm;
        left=duration;
        if(!previousTie){phase=0;envelope=0;envStage=0;}
    }
    event=&s->events[index];
    if(event->semitone!=-128) {
        midi=(Uint16)(60+(int16)roots[key%7]+event->semitone);
        MusicMidi=midi;
        release=duration/4;if(release>480)release=480;
        /* Tied equal notes keep one continuous envelope and phase. */
        if(!event->tie && left<=release) {
            if(envelope>69)envelope-=69;else envelope=0;
        } else if(envStage==0) {
            envelope+=137;if(envelope>=32767){envelope=32767;envStage=1;}
        } else if(envStage==1) {
            envelope-=7;if(envelope<=22937){envelope=22937;envStage=2;}
        }
        output=(int16)(((int32)PianoWaveAt(phase)*envelope)>>15);
        phase+=MidiPhaseInc[midi];
    } else {envelope=0;MusicMidi=0;}
    left--;MusicSampleCount++;
    return output;
}

static Uint16 applied,pending;
static int32 fade;
void AudioEngineInit(void)
{
    PianoAudioInit();AudioControl=0;applied=0;pending=0;fade=0;
    EffectsReset();MusicReset(0);
}
int16 AudioEngineNext(void)
{
    Uint16 requested=AudioControl&0x7FFU;  /* include bit10 restart */
    int16 raw;Uint16 old;
    pending=requested;
    if(pending!=applied) {
        if(fade>0){fade-=137;if(fade<0)fade=0;}
        if(fade==0) {
            old=applied;applied=pending;
            if(((old^applied)&1027U) || (!(old&4U) && (applied&4U)))
                MusicReset(applied&3U);
            EffectsReset();
        }
    } else if(fade<32767){fade+=137;if(fade>32767)fade=32767;}
    if(applied&4U) {
        raw=(applied&8U)?MusicNext(applied&3U,(applied>>4)&7U):0;
        raw=EffectsNext(raw,(applied>>7)&7U);
    } else raw=PianoAudioNext();
    return (int16)(((int32)raw*fade)>>15);
}
