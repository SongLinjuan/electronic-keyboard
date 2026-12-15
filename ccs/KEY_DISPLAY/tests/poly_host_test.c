#include <stdio.h>
#include <stdlib.h>
#include "../piano_audio.h"
#include "../keyboard_logic.h"
static void check(int ok,const char *message)
{if(!ok){fprintf(stderr,"FAIL: %s\n",message);exit(1);}}
static unsigned countbits(unsigned x)
{unsigned n=0;while(x){n+=x&1;x>>=1;}return n;}
/* Ideal no-diode matrix: a driven-low column pulls down its whole connected
   row/column component. Unselected columns are high impedance. */
static Uint16 electricalScan(Uint16 actual)
{
    unsigned c,r,j,columns,rows,oldrows,oldcols;Uint16 raw=0;
    for(c=0;c<3;c++) {
        columns=1U<<c;rows=0;
        do {
            oldrows=rows;oldcols=columns;
            for(r=0;r<3;r++)for(j=0;j<3;j++)
                if(actual&(1U<<(r*3+j))) {
                    if(columns&(1U<<j))rows|=1U<<r;
                    if(rows&(1U<<r))columns|=1U<<j;
                }
        }while(oldrows!=rows || oldcols!=columns);
        for(r=0;r<3;r++)if(rows&(1U<<r))raw|=1U<<(r*3+c);
    }
    return raw;
}
int main(void)
{
    unsigned mask,previous,mode,n,i;int16 sample;FILE *f;Uint16 raw,accepted;
    check(sizeof(Uint32)==4 && sizeof(int16)==2,"integer widths");
    for(mask=0;mask<512;mask++) {
        raw=electricalScan((Uint16)mask);
        if(!MatrixHasGhost(raw))check(raw==mask,"ambiguous keys never accepted");
    }
    check(!MatrixHasGhost(electricalScan(21)),"1,3,5 triad is identifiable");
    check(MatrixHasGhost(electricalScan(25)),"1,4,5 rectangle is blocked");
    for(previous=0;previous<128;previous++)if(countbits(previous)<=3)
        for(mask=0;mask<128;mask++) {
            accepted=KeepThreeNotes((Uint16)previous,(Uint16)mask);
            check(countbits(accepted)<=3 && !(accepted&~mask),"three-key admission");
            check((accepted&(previous&mask))==(previous&mask),"keep held voices");
        }
    for(mode=0;mode<7;mode++)for(mask=1;mask<128;mask++)if(countbits(mask)<=3) {
        PianoAudioInit();PianoCommand=(Uint16)((mode<<7)|mask);
        for(i=0;i<1800;i++) {
            sample=PianoAudioNext();
            check(abs(sample)<25000 && AudioVoiceCount<=3,"three-voice headroom");
        }
        check(AudioVoiceCount==countbits(mask),"all requested voices sounding");
        PianoCommand=0;
        for(i=0;i<500;i++)PianoAudioNext();
        for(i=0;i<20;i++)check(PianoAudioNext()==0 && AudioVoiceCount==0,"exact final silence");
    }
    PianoAudioInit();PianoCommand=21;
    for(n=0;n<1800;n++)PianoAudioNext();
    PianoCommand=17; /* Remove 3, keep 1 and 5. */
    for(n=0;n<600;n++)PianoAudioNext();
    check(AudioVoiceCount==2,"independent note release");
    PianoCommand=(1U<<7)|21; /* Change all held notes to D major. */
    for(n=0;n<1200;n++)PianoAudioNext();
    check(AudioVoiceCount==3,"mode change reallocates three voices");
    f=fopen("validation/poly_triad.pcm","wb");check(f!=NULL,"PCM file");
    PianoAudioInit();PianoCommand=21;
    for(i=0;i<48000;i++){sample=PianoAudioNext();fwrite(&sample,2,1,f);}
    fclose(f);
    printf("PASS: all 512 electrical matrix combinations, admission, 441 mode/chord combinations, independent release, transposition and silence.\n");
    return 0;
}
