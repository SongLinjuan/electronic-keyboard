/****************************************读取3行IO电平状态************************************************/
void KX_AllStatus(void)
{
	KX_Status[1] = KX1_STATUS;
	KX_Status[2] = KX2_STATUS;
	KX_Status[3] = KX3_STATUS;
}
/*****************************************************************************************************/

/**********************读取当前按下的键值：0=无键，1~9=对应按键***************/
/* Select exactly one low column; all other columns are high impedance.
   YH V2.5 has row pullups but NO per-key diodes. */
Uint16 ReadRawKey(void)
{
    Uint16 col,row,mask=0;
    EALLOW;
    GpioCtrlRegs.GPBDIR.all &= ~0x00070000UL;
    EDIS;
    GpioDataRegs.GPBCLEAR.all=0x00070000UL;
    for(col=0;col<3;col++) {
        EALLOW;
        GpioCtrlRegs.GPBDIR.all |= 1UL<<(16+col);
        EDIS;
        DELAY_US(KEY_SETTLE_US);
        KX_AllStatus();
        for(row=0;row<3;row++)if(!KX_Status[row+1])
            mask|=1U<<(row*3+col);
        EALLOW;
        GpioCtrlRegs.GPBDIR.all &= ~(1UL<<(16+col));
        EDIS;
    }
    return mask;
}
void KeyScan(void)
{
    static Uint16 rawLast=0,cnt=0;
    Uint16 raw=ReadRawKey();
    if(raw==rawLast){if(cnt<KEY_DEBOUNCE_TICKS)cnt++;}
    else {rawLast=raw;cnt=0;}
    if(cnt>=KEY_DEBOUNCE_TICKS) {
        KeyGhost=MatrixHasGhost(raw);
        KeyMask=KeyGhost?0:raw;
    }
}
/*******************************按键IO初始化***********************************/
void Init_KeyGpio(void)
{
	EALLOW;

	//////////////////////////////以下3个IO口设置为输出，作为列扫描////////////////////////////

	//初始化列1的GPIO48
	GpioCtrlRegs.GPBPUD.bit.GPIO48 = 1;   									// Disable column pullup; idle high impedance
	GpioDataRegs.GPBCLEAR.bit.GPIO48 = 1;   									// Load output latch
	GpioCtrlRegs.GPBMUX2.bit.GPIO48 = 0;  									// GPIO48 = GPIO
	GpioCtrlRegs.GPBDIR.bit.GPIO48 = 0;   									// GPIO48 = output

	//初始化列2的GPIO49
	GpioCtrlRegs.GPBPUD.bit.GPIO49 = 1;   									// Disable column pullup; idle high impedance
	GpioDataRegs.GPBCLEAR.bit.GPIO49 = 1;   									// Load output latch
	GpioCtrlRegs.GPBMUX2.bit.GPIO49 = 0;  									// GPIO49 = GPIO
	GpioCtrlRegs.GPBDIR.bit.GPIO49 = 0;   									// GPIO49 = output

	//初始化列3的GPIO50
	GpioCtrlRegs.GPBPUD.bit.GPIO50 = 1;   									// Disable column pullup; idle high impedance
	GpioDataRegs.GPBCLEAR.bit.GPIO50 = 1;   									// Load output latch
	GpioCtrlRegs.GPBMUX2.bit.GPIO50 = 0;  									// GPIO50 = GPIO
	GpioCtrlRegs.GPBDIR.bit.GPIO50 = 0;   									// GPIO50 = output

	//////////////////////////////以下3个IO口设置为输入，作为行扫描////////////////////////////

	//初始化行1的GPIO12
	GpioCtrlRegs.GPAPUD.bit.GPIO12 = 0;   									// Enable pullup on GPIO12
	GpioCtrlRegs.GPAMUX1.bit.GPIO12 = 0;  									// 设置为一般IO口
	GpioCtrlRegs.GPADIR.bit.GPIO12  = 0;   									// IO口方向为输入

	//初始化行2的GPIO13
	GpioCtrlRegs.GPAPUD.bit.GPIO13 = 0;   									// Enable pullup on GPIO13
	GpioCtrlRegs.GPAMUX1.bit.GPIO13 = 0;  									// 设置为一般IO口
	GpioCtrlRegs.GPADIR.bit.GPIO13  = 0;   									// IO口方向为输入

	//初始化行3的GPIO14
	GpioCtrlRegs.GPAPUD.bit.GPIO14 = 0;   									// Enable pullup on GPIO14
	GpioCtrlRegs.GPAMUX1.bit.GPIO14  = 0;  									// 设置为一般IO口
	GpioCtrlRegs.GPADIR.bit.GPIO14   = 0;   									// IO口方向为输入

    GpioDataRegs.GPBCLEAR.all=0x00070000UL;
    GpioCtrlRegs.GPBDIR.all &= ~0x00070000UL;
    GpioCtrlRegs.GPBPUD.all |= 0x00070000UL;
    EDIS;
}
/*****************************************************************************************************/

/*******************************音频(McBSP-A)引脚初始化***********************************/
/* 注意：这里不能直接调用 DSP2833x_Mcbsp1.c 里的 InitMcbspaGpio()，
   该函数还会配置 McBSP-B 的 GPIO1/GPIO3/GPIO24~27，
   其中 GPIO1 是 LCD1602 的 EN、GPIO3 是 LCD 的 D1，会把LCD冲掉。
   因此只配置 McBSP-A 使用的引脚。 */
void Init_AudioGpio(void)
{
	EALLOW;

	GpioCtrlRegs.GPAMUX2.bit.GPIO20 = 2;	// GPIO20 = MDXA
	GpioCtrlRegs.GPAMUX2.bit.GPIO21 = 2;	// GPIO21 = MDRA
	GpioCtrlRegs.GPAMUX2.bit.GPIO22 = 2;	// GPIO22 = MCLKXA
	GpioCtrlRegs.GPAMUX2.bit.GPIO23 = 2;	// GPIO23 = MFSXA
	GpioCtrlRegs.GPBMUX2.bit.GPIO58 = 1;	// GPIO58 = MCLKRA
	GpioCtrlRegs.GPBMUX2.bit.GPIO59 = 1;	// GPIO59 = MFSRA

	GpioCtrlRegs.GPAPUD.bit.GPIO20 = 0;		// 使能内部上拉
	GpioCtrlRegs.GPAPUD.bit.GPIO21 = 0;
	GpioCtrlRegs.GPAPUD.bit.GPIO22 = 0;
	GpioCtrlRegs.GPAPUD.bit.GPIO23 = 0;
    GpioCtrlRegs.GPAQSEL2.bit.GPIO20=3;
    GpioCtrlRegs.GPAQSEL2.bit.GPIO21=3;
    GpioCtrlRegs.GPAQSEL2.bit.GPIO22=3;
    GpioCtrlRegs.GPAQSEL2.bit.GPIO23=3;
    GpioCtrlRegs.GPBQSEL2.bit.GPIO58=3;
    GpioCtrlRegs.GPBQSEL2.bit.GPIO59=3;


	EDIS;
}
/*****************************************************************************************************/

/*******************************I2C-A初始化(与Codec例程保持一致)***********************************/
void Init_I2CA(void)
{
	I2caRegs.I2CSAR = 0x001A;        // AIC23从地址

	#if (CPU_FRQ_150MHZ)
		I2caRegs.I2CPSC.all = 14;   // 150/15 = 10MHz
	#endif
	#if (CPU_FRQ_100MHZ)
		I2caRegs.I2CPSC.all = 9;    // 100/10 = 10MHz
	#endif

	I2caRegs.I2CCLKL = 100;          // NOTE: must be non zero
	I2caRegs.I2CCLKH = 100;          // NOTE: must be non zero
	I2caRegs.I2CIER.all = 0x24;      // Enable SCD & ARDY interrupts

	I2caRegs.I2CMDR.all = 0x0420;    // Take I2C out of reset, Stop I2C when suspended
	I2caRegs.I2CFFTX.all = 0x6000;   // Enable FIFO mode and TXFIFO
	I2caRegs.I2CFFRX.all = 0x2040;   // Enable RXFIFO, clear RXFFINT
}
/*****************************************************************************************************/

