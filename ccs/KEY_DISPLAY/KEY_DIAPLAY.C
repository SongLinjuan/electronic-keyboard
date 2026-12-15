/* F28335, 3x3 keyboard + LCD1602 + AIC23. Based on teammate KEY_DISPLAY.
 * Real-time audio runs in MXINTA only; main never writes the audio registers.
 * McBSP single 32-bit word = two contiguous PCM16 channels per codec frame.
 */
#include "DSP2833x_Device.h"
#include "DSP2833x_Examples.h"
#include "piano_audio.h"
#include "keyboard_logic.h"
#include "app_controls.h"
#define uchar unsigned char
#define KEY_SETTLE_US 200
#define KEY_DEBOUNCE_TICKS 3
#define KX1_STATUS GpioDataRegs.GPADAT.bit.GPIO12
#define KX2_STATUS GpioDataRegs.GPADAT.bit.GPIO13
#define KX3_STATUS GpioDataRegs.GPADAT.bit.GPIO14
/* 0=normal piano; 1=fixed C4 (ignore keys); 2=digital zero (noise isolation). */
#ifndef AUDIO_DIAGNOSTIC
#define AUDIO_DIAGNOSTIC 0
#endif
Uint16 KX_Status[4]={0};
volatile Uint16 KeyMask=0,KeyGhost=0;
volatile Uint16 AcceptedNoteMask=0,KeyOverflow=0;
static const char ModeName[7]={'C','D','E','F','G','A','B'};

volatile Uint16 UiMillis=0;
volatile Uint32 AudioFrameCount=0, AudioSyncErrors=0, AudioIsrMaxCycles=0;
static int16 nextSample=0;

/* Key scanner and GPIO helpers are defined in key_support.inc below. */
extern void Init_lcd_Port(void);
extern void LCD_init(void);
extern void LCD_write_command(uchar command);
extern void show(uchar *text);
extern void init_AIC23(void);
interrupt void McbspaTxIsr(void);

#include "key_support.inc"

static void InitAudioStream(void)
{
    EALLOW;
    SysCtrlRegs.PCLKCR0.bit.MCBSPAENCLK=1;
    PieVectTable.MXINTA=&McbspaTxIsr;
    EDIS;
    McbspaRegs.MFFINT.all=0;
    McbspaRegs.SPCR1.all=0;
    McbspaRegs.SPCR2.all=0x0200; /* FREE, external clock; XINTM=0 (XRDY). */
    McbspaRegs.PCR.all=0x0001;   /* Same edge/polarity as teammate codec demo. */
    McbspaRegs.XCR1.all=0x00A0; /* ONE 32-bit word/frame; upper16 L, lower16 R. */
    McbspaRegs.XCR2.all=0x0004; /* One phase, zero data delay, ignore extra FS. */
    McbspaRegs.RCR1.all=0x00A0;
    McbspaRegs.RCR2.all=0x0004;
    /* Arm the full interrupt path BEFORE releasing XRST, so the initial
       XRDY transition cannot be lost. Do not preload DXR while in reset. */
    PieCtrlRegs.PIECTRL.bit.ENPIE=1;
    PieCtrlRegs.PIEACK.all=PIEACK_GROUP6;
    /* F28335 TRM: MXINTA is INT6.6 (MXINTB is INT6.4). */
    PieCtrlRegs.PIEIER6.bit.INTx4=0;
    PieCtrlRegs.PIEIER6.bit.INTx6=1;
    IER|=M_INT6;
    McbspaRegs.MFFINT.bit.XINT=1;
    McbspaRegs.SPCR2.bit.XRST=1;
    DELAY_US(2);
    /* Seed an already-ready transmitter once; subsequent interrupts are
       hardware XRDY events. No software timer pretends audio was sent. */
    if(McbspaRegs.SPCR2.bit.XRDY)
        PieCtrlRegs.PIEIFR6.bit.INTx6=1;
    EINT;
    ERTM;
}

interrupt void McbspaTxIsr(void)
{
    Uint32 began=CpuTimer2Regs.TIM.all,used;
    /* Write immediately; calculate the following frame AFTER serving DXR.
       DXR2 must precede DXR1, which commits the full 32-bit transfer. */
    McbspaRegs.DXR2.all=(Uint16)nextSample;
    McbspaRegs.DXR1.all=(Uint16)nextSample;
    if(McbspaRegs.SPCR2.bit.XSYNCERR) {
        AudioSyncErrors++;
        McbspaRegs.SPCR2.bit.XSYNCERR=0;
    }
    nextSample=AudioEngineNext();
    AudioFrameCount++;
    used=began-CpuTimer2Regs.TIM.all;
    if(used>AudioIsrMaxCycles)AudioIsrMaxCycles=used;
    PieCtrlRegs.PIEACK.all=PIEACK_GROUP6;
}

static void UpdateLCD(void)
{
    uchar first[17],second[17];
    Uint16 i,d,n=0,pos=0,notes=AcceptedNoteMask;
    static const Uint16 roots[7]={0,2,4,5,7,9,11};
    static const char letters[12]={'C','C','D','D','E','F','F','G','G','A','A','B'};
    static const Uint16 sharp[12]={0,1,0,1,0,0,1,0,1,0,1,0};
    for(i=0;i<16;i++){first[i]=' ';second[i]=' ';}
    first[16]=0;second[16]=0;
    for(d=0;d<7;d++)if(notes&(1U<<d))n++;
    first[0]='K';first[1]=':';first[2]=ModeName[KeyMode];
    first[4]='N';first[5]=':';first[6]='0'+n;
    first[8]='D';first[9]=':';pos=10;
    for(d=0;d<7;d++)if(notes&(1U<<d)) {
        if(pos>10)first[pos++]=',';
        first[pos++]='1'+d;
    }
    if(!n)first[10]='-';
    if(KeyOverflow)first[15]='!';
    pos=0;
    for(d=0;d<7;d++)if(notes&(1U<<d)) {
        Uint16 semitone=roots[KeyMode]+roots[d],pitch=semitone%12;
        if(pos)second[pos++]=' ';
        second[pos++]=letters[pitch];
        if(sharp[pitch])second[pos++]='#';
        second[pos++]='4'+semitone/12;
    }
    if(!n)second[0]='-';
    if(KeyGhost) {
        const char *warning="GHOST: RELEASE";
        for(i=0;i<16;i++)second[i]=' ';
        for(i=0;warning[i];i++)second[i]=warning[i];
    }
    if(AppMode) {
        const char *name=Songs[SongNumber].name;
        const char *state=MusicFinished?"DONE":(PlaybackRun?"PLAY":(MusicEventIndex?"PAUS":"STOP"));
        static const char *effects[8]={"ORG","POP","ROCK","JAZZ","DANCE","COUN","CLAS","BLUES"};
        Uint16 event=MusicEventIndex,total=Songs[SongNumber].count;
        for(i=0;i<16;i++){first[i]=' ';second[i]=' ';}
        first[0]='S';first[1]='1'+SongNumber;
        for(i=0;name[i] && i<9;i++)first[3+i]=name[i];
        for(i=0;i<4;i++)first[12+i]=state[i];
        second[0]=ModeName[KeyMode];
        for(i=0;effects[EffectMode][i];i++)second[2+i]=effects[EffectMode][i];
        second[8]='0'+event/100;second[9]='0'+(event/10)%10;second[10]='0'+event%10;
        second[11]='/';second[12]='0'+total/100;second[13]='0'+(total/10)%10;second[14]='0'+total%10;
        if(KeyGhost){second[15]='G';}
    } else first[15]=KeyOverflow?'!':'P';
    LCD_write_command(0x80);show(first);
    LCD_write_command(0xC0);show(second);
}

void main(void)
{
    Uint16 lastScan=0,lastLCD=0,now;
    Uint32 previousTicks,ticksNow,uiRemainder=0;
    InitSysCtrl();
    DINT;InitPieCtrl();IER=0;IFR=0;InitPieVectTable();
    Init_KeyGpio();Init_lcd_Port();Init_AudioGpio();InitI2CGpio();
    Init_I2CA();init_AIC23();LCD_init();
    InitCpuTimers();
    /* Free-running cycle counter only, no timer interrupt. */
    CpuTimer2Regs.TCR.bit.TSS=1;
    CpuTimer2Regs.PRD.all=0xffffffffUL;
    CpuTimer2Regs.TPR.all=0;CpuTimer2Regs.TPRH.all=0;
    CpuTimer2Regs.TCR.bit.TRB=1;
    CpuTimer2Regs.TCR.bit.TIE=0;
    CpuTimer2Regs.TCR.bit.FREE=1;
    CpuTimer2Regs.TCR.bit.TSS=0;
    AudioEngineInit();AppInit();UpdateLCD();InitAudioStream();
    previousTicks=CpuTimer2Regs.TIM.all;
    for(;;) {
        /* Independent UI clock: keyboard remains usable if audio clocks stop.
           InitSysCtrl configures this project for 150 MHz. */
        ticksNow=CpuTimer2Regs.TIM.all;
        uiRemainder+=previousTicks-ticksNow;
        previousTicks=ticksNow;
        while(uiRemainder>=150000UL){uiRemainder-=150000UL;UiMillis++;}
        now=UiMillis;
        if((Uint16)(now-lastScan)>=5) {
            lastScan=now;KeyScan();
            AppHandleKeys(KeyMask,KeyGhost);
            if(!AppMode) {
                AcceptedNoteMask=KeepThreeNotes(AcceptedNoteMask,KeyMask&127U);
                KeyOverflow=((KeyMask&127U)!=AcceptedNoteMask);
            } else {AcceptedNoteMask=0;KeyOverflow=0;}
#if AUDIO_DIAGNOSTIC == 1
            PianoCommand=1; /* C major, degree 1 bit. */
#elif AUDIO_DIAGNOSTIC == 2
            PianoCommand=0;
#else
            PianoCommand=(KeyMode<<7)|AcceptedNoteMask;
#endif
        }
        /* LCD blocks main, but interrupts continue to feed stereo audio. */
        /* 10Hz refresh; slow UI work remains outside the audio interrupt. */
        if((Uint16)(now-lastLCD)>=100) {lastLCD=now;UpdateLCD();}
    }
}
