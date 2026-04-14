#include "ultrasound.h"
#include "intrins.h"

sbit Tx=P1^0;
sbit Rx=P1^1;

void Delay12us(void)	//@12.000MHz
{
	unsigned char data i;

	_nop_();
	_nop_();
	i = 38;//33~50
	while (--i);
}

//8个40kHz

void Ut_Wave_Init()
{
	unsigned char i;
	EA=0;
	for(i=0;i<8;i++)
	{
		Tx=1;
		Delay12us();
		Tx=0;
		Delay12us();
	}
	EA=1;
}
// S=VT/2
// V=340m/s=34000cm/s
// T-> 1us -> 10^(-6)s
// VT/2->0.034cm/2=0.017cm
unsigned char Ut_Wave_Data()
{
	unsigned int time;
	CMOD = 0x00;
	CH=CL=0;
	Ut_Wave_Init();
	CR=1;//开始计时
	while((Rx==1)&&(CF==0));//等待接收到返回信号或者时间溢出
	CR=0;//停止计时
	//不是溢出，而是接收到了返回信号
	if(CF==0)
	{
		time = CH<<8|CL;
		return (time*0.017);
	}
	//没有接收到返回信号，溢出
	else
	{
		CF=0;
		return 0;
	}
}