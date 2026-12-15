//###########################################################################
//
// FILE:    AIC23.c
//
// TITLE:   DSP2833x Device AIC23 Initialization & Support Functions.
//
//###########################################################################
#include "DSP2833x_Device.h"     // DSP2833x Headerfile Include File
#include "DSP2833x_Examples.h"   // DSP2833x Examples Include File

#include "CODEC.h"

//#undef  CODEC_ADDR
//#define CODEC_ADDR 0x1A

//MCLK = 12 MHz

#define FS 48000    //Sample frequency ,is one of 96000 48000 32000 8000，Same as Fs

#if FS == 96000
    #define SR  7           //采样率为96KHz
#elif FS == 48000
    #define SR  0           //采样率为48KHz
#elif FS == 32000
    #define SR  6           //采样率为32KHz
#elif FS == 8000
    #define SR  3           //采样率为8KHz
#else
    #define SR  0           //采样率为48KHz
#endif

/* 0=success, 1=bus/stop timeout, 2=NACK, 3=arbitration lost,
   4=completion timeout. Inspect these in CCS after initialization. */
volatile Uint16 CodecWriteOK=0,CodecWriteErrors=0;
volatile Uint16 CodecLastError=0,CodecLastFailedRegister=0xffff;
Uint16 AIC23Write(int Address,int Data);
void AIC23_Delay(int time);

/*------------------------------------------------------------------------------------*/
//
// Config CODEC control registers
//
/*------------------------------------------------------------------------------------*/

	// 数字音频接口格式设置
	// AIC23为主模式,数据为DSP模式,数据长度16位   
 Uint16 Digital_Audio_Inteface_Format[2]={
 	Codec_DAIF_REV,
 	DAIF_MS(1)+DAIF_LRSWAP(0)+DAIF_LRP(0)+DAIF_IWL(0)+DAIF_FOR(3)};

	// AIC23的波特率设置,采样率为48k,CLKIN=CLKOUT=MCLK SRC_SR(0)--48K采样率 SRC_SR(6)--32K采样率 SRC_SR(7)--96K采样率
	// 时钟模式设为USB模式,基过采样率为250Fs
 Uint16 Sample_Rate_Control[2] = {
 	Codec_SRC_REV,
 	SRC_CLKIN(0)+SRC_CLKOUT(0)+SRC_SR(SR)+SRC_BOSR(0)+SRC_USB(1)};

	// AIC23寄存器复位
 Uint16 Reset[2] ={
 	Codec_RST_REV,
 	RST_RES};

	// AIC23节电方式设置，所有部分均处于工作状态
 Uint16 Power_Down_Control[2] ={
 	Codec_PDC_REV,
 	PDC_DEFAULT};

	// AIC23模拟音频的控制:关掉侧音
	// DAC使能,ADC输入选择为音频输入
	//将AAPC_INSEL(x)设为0，选择Line输入,注意实验跳线的选择
	//将AAPC_INSEL(x)设为1，选择Microphone输入,注意实验跳线的选择
 Uint16 Analog_Aduio_Path_Control[2] = {
  	Codec_AAPC_STA2(0),
  	AAPC_STA10(0)+AAPC_STE(0)+AAPC_DAC(1)+AAPC_BYP(0)+AAPC_INSEL(0)+AAPC_MICM(0)+AAPC_MICB(0)};

	// AIC23数字音频通路的控制
	// 禁止ADC高通滤波
 Uint16 Digital_Audio_Path_Control[2] ={
  	Codec_DAPC_REV,
  	DAPC_DACM(0)+DAPC_DEEMP(0)+DAPC_ADCHP(0)};

	// AIC23数字接口的使能
 Uint16 Digital_Interface_Activation[2] ={
 	Codec_DIA_REV,
 	DIA_ACT(1)};

	// AIC23左通路音频调节	
 Uint16 Left_Line_Input_Volume_Control[2] ={
  	Codec_LLIVC_LPS(0),
  	LLIVC_LIM(0)+LLIVC_LIV(23)};

	// AIC23右通路音频调节
 Uint16 Right_Line_Input_Volume_Control[2] = {
 	Codec_RLIVC_RLS(0),
 	RLIVC_RIM(0)+RLIVC_RIV(23)};

	// AIC23耳机左通路音频调节
 Uint16 Left_Headphone_Volume_Control[2] = {
 	Codec_LHPVC_LRS(0),
 	LHPVC_LZC(0)+LHPVC_LHV(121)};

	// AIC23耳机右通路音频调节
 Uint16 Right_Headphone_Volume_Control[2] = {
 	Codec_RHPVC_RLS(0),
 	LHPVC_RZC(0)+LHPVC_RHV(121)};
 	
 	/***********************************************************/
void init_AIC23(void)
{
    CodecWriteOK=0;CodecWriteErrors=0;CodecLastError=0;
    CodecLastFailedRegister=0xffff;
    DELAY_US(10000);
    AIC23Write(Codec_RST_REV,RST_RES);
    DELAY_US(2000);

    /*设置左声道Line输入的音量*/
    AIC23Write( Left_Line_Input_Volume_Control[0],  //AIC23 Register Address
                Left_Line_Input_Volume_Control[1]   //AIC23 Register Data
                );
    AIC23_Delay(100);

    /*设置右声道Line输入的音量*/
    AIC23Write( Right_Line_Input_Volume_Control[0],  //AIC23 Register Address
                Right_Line_Input_Volume_Control[1]   //AIC23 Register Data
                );

    AIC23_Delay(100);

    /*设置左声道耳机音量*/
    AIC23Write( Left_Headphone_Volume_Control[0],  //AIC23 Register Address
                Left_Headphone_Volume_Control[1]   //AIC23 Register Data
               );

    AIC23_Delay(100);

    /*设置右声道耳机音量*/
    AIC23Write( Right_Headphone_Volume_Control[0],  //AIC23 Register Address
                Right_Headphone_Volume_Control[1]   //AIC23 Register Data
               );

    AIC23_Delay(100);

     /*设置AIC23模拟通路*/
    AIC23Write( Analog_Aduio_Path_Control[0],  //AIC23 Register Address
                Analog_Aduio_Path_Control[1]   //AIC23 Register Data
               );

    AIC23_Delay(100);

    /*设置数字通路*/
    AIC23Write( Digital_Audio_Path_Control[0],  //AIC23 Register Address
                Digital_Audio_Path_Control[1]   //AIC23 Register Data
               );

    AIC23_Delay(100);

	/*设置AIC23各部分均工作*/
    AIC23Write( Power_Down_Control[0],  //AIC23 Register Address
                Power_Down_Control[1]	//AIC23 Register Data
	    	   );

    AIC23_Delay(100);

	/*设置AIC23的数字接口*/
    AIC23Write( Digital_Audio_Inteface_Format[0],  //AIC23 Register Address
                Digital_Audio_Inteface_Format[1]   //AIC23 Register Data
               );

    AIC23_Delay(100);

	/*设置AIC23的采样率*/
    AIC23Write( Sample_Rate_Control[0],  //AIC23 Register Address
                Sample_Rate_Control[1]   //AIC23 Register Data
               );

    AIC23_Delay(100);

    /*设置AIC23各部分均工作*/
	/*启动AIC23*/
    AIC23Write( Digital_Interface_Activation[0],  //AIC23 Register Address
                Digital_Interface_Activation[1]   //AIC23 Register Data
                );
}

Uint16 AIC23Write(int Address,int Data)
{
    Uint16 n,error=0;
    /* Blocking only at startup. All waits are bounded; no silent drops. */
    for(n=0;n<1000;n++) {
        if(!I2caRegs.I2CMDR.bit.STP && !I2caRegs.I2CSTR.bit.BB)break;
        DELAY_US(10);
    }
    if(n==1000){error=1;goto failed;}
    I2caRegs.I2CSTR.all=0x0027; /* W1C: SCD, ARDY, NACK, ARBL. */
    I2caRegs.I2CFFTX.bit.TXFFRST=0;
    I2caRegs.I2CFFTX.bit.TXFFRST=1;
    I2caRegs.I2CSAR=0x1A;
    I2caRegs.I2CCNT=2;
    I2caRegs.I2CDXR=(Uint16)Address;
    I2caRegs.I2CDXR=(Uint16)Data;
    I2caRegs.I2CMDR.all=0x6E20;
    for(n=0;n<1000;n++) {
        if(I2caRegs.I2CSTR.bit.NACK){error=2;break;}
        if(I2caRegs.I2CSTR.bit.ARBL){error=3;break;}
        if(I2caRegs.I2CSTR.bit.SCD) {
            I2caRegs.I2CSTR.all=0x0020;
            CodecWriteOK++;
            return I2C_SUCCESS;
        }
        DELAY_US(10);
    }
    if(!error)error=4;
failed:
    CodecWriteErrors++;
    CodecLastError=error;
    CodecLastFailedRegister=(Uint16)Address;
    /* Reset the controller to leave a timed-out transaction. Keep timing
       and FIFO configuration, and allow the remaining writes to diagnose. */
    I2caRegs.I2CMDR.all=0;
    DELAY_US(10);
    I2caRegs.I2CMDR.all=0x0420;
    I2caRegs.I2CFFTX.bit.TXFFRST=0;
    I2caRegs.I2CFFTX.bit.TXFFRST=1;
    I2caRegs.I2CSTR.all=0x0027;
    return error;
}

void AIC23_Delay(int time)
{
    /* Real hardware delay; unlike an empty C loop, optimization keeps it. */
    while(time-->0) { DELAY_US(100); }
}
/******************************************************************************/
//	No more
/******************************************************************************/


