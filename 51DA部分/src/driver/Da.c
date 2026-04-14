#include "Da.h"
#include "iic.h"
#include "math.h"


unsigned char Sin_Da_Num;
unsigned char Sin_Index;

unsigned char Tri_Da_Num;
unsigned char Tri_Index;

unsigned char Square_Da_Num;
unsigned char Square_Index;

unsigned char Da_Mode=0;//0为生成正弦波，1为生成三角波，2为生成方波
unsigned char Da_Max=100;//从30到100变化

unsigned char Tri_Output(unsigned char Num)
{
	if(Num<=45)
	{
		return 90+Num*2;
	}
	else if((45<Num)&&(Num<=90))
	{
		return 270-Num*2;
	}
	else if((90<Num)&&(Num<=135))
	{
		return 270-Num*2;
	}
	else
	{
		return (Num-135)*2;
	}
}

void Da_Proc(void)
{
	if(Da_Mode==0)
	{
		Tri_Index=0;
		Square_Index=0;
		Sin_Da_Num=90+90*sin(2.0 * 3.14 * Sin_Index/180.0);
	    Sin_Index++;
	    Sin_Index=Sin_Index%180;
	    Da_Write(Da_Max*Sin_Da_Num/100);
	}
	else if(Da_Mode==1)
	{
		Square_Index=0;
		Sin_Index=0;
		Tri_Da_Num=Tri_Output(Tri_Index);
		Tri_Index++;
		Tri_Index=Tri_Index%180;
		Da_Write(Da_Max*Tri_Da_Num/100);
	}
	else
	{
		Sin_Index=0;
		Tri_Index=0;
		if(Square_Index<90)
		{
			Square_Da_Num=179;
		}
		else
		{
			Square_Da_Num=0;
		}
		Square_Index++;
		Square_Index=Square_Index%180;
		Da_Write(Da_Max*Square_Da_Num/100);
	}
}
