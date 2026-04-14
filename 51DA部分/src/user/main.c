#include <STC15F2K60S2.H>
//自定义头文件
#include "iic.h"
#include "uart.h"
#include "Da.h"
#include "key.h"
#include "init.h"
//系统头文件
#include "stdio.h"
#include "string.h"
#include "intrins.h"



void Uart_Proc();
void Key_Proc();

idata unsigned char Key_Val, Key_Down, Key_Old, Key_Up;			 // 按键状态变量
unsigned char Da_Task_Period=20;

idata unsigned long int uwTick=0;//系统计时
idata unsigned char task_num;


typedef struct
{
	void (*task_func)(void);//任务函数
	unsigned long int rate_ms;//任务周期
	unsigned long int last_ms;//上次执行的时间
}tesk_t;


idata tesk_t Scheduler_Task[]=
{
	{Uart_Proc,30,0},
	{Da_Proc,20,0},
	{Key_Proc,25,0}
};



void Scheduler_Init()
{
	task_num = sizeof(Scheduler_Task)/sizeof(tesk_t);
}

void Scheduler_Run()
{
	unsigned char i;
	for(i=0;i<task_num;i++)
	{
		unsigned long int now_time = uwTick;//获取当前时间
		if(now_time>=(Scheduler_Task[i].rate_ms+Scheduler_Task[i].last_ms))
		{
			Scheduler_Task[i].last_ms = now_time;
			Scheduler_Task[i].task_func();
		}
	}
}



unsigned char Uart_Buf[20];
unsigned char Uart_Rx_Index;
unsigned char Uart_Recv_Tick;
unsigned char Uart_Rx_Flag;

void Key_Proc()
{
	Key_Val = Key_Read();					  // 读取按键值
	Key_Down = Key_Val & (Key_Old ^ Key_Val); // 检测下降沿
	Key_Up = ~Key_Val & (Key_Old ^ Key_Val);  // 检测上升沿
	Key_Old = Key_Val;						  // 更新按键状态
	
	if(Key_Down==4)
	{
		Da_Mode++;
		Da_Mode=Da_Mode%3;
	}
	else if(Key_Down==5)
	{
		Da_Task_Period++;
		if(Da_Task_Period>=40)
		{
			Da_Task_Period=40;
		}
		Scheduler_Task[1].rate_ms=Da_Task_Period;

		
	}
	else if(Key_Down==6)
	{
		Da_Task_Period--;
		if(Da_Task_Period<=8)
		{
			Da_Task_Period=8;
		}
		Scheduler_Task[1].rate_ms=Da_Task_Period;
	}
	else if(Key_Down==7)
	{
		Da_Max++;
		if(Da_Max>=100)
		{
			Da_Max=100;
		}
	}
	else if(Key_Down==8)
	{
		Da_Max--;
		if(Da_Max<=30)
		{
			Da_Max=30;
		}
	}
}

void Uart_Proc()
{
	unsigned char Da_Period=0;
	unsigned char DaMax=0;
	idata unsigned char DaMode[8]={"Da_Mode:"};
	idata unsigned char Daperiod[10]={"Da_Period:"};
	idata unsigned char Da_M[7]={"Da_Max:"};
	idata unsigned char Mode_Num[3]={"012"};
	if(Uart_Rx_Index==0)return;
	if(Uart_Recv_Tick>=10)
	{
		Uart_Rx_Flag=0;
		Uart_Recv_Tick=0;
		if (strncmp(Uart_Buf,DaMode, 8) == 0)
		{
			if (strncmp(Uart_Buf + 8,&Mode_Num[0] ,1 ) == 0)
			{     	
                  Da_Mode = 0;
            } 
            else if (strncmp(Uart_Buf + 8,&Mode_Num[1] ,1 ) == 0)
			{
                  Da_Mode = 1;
            } 
            else
		    {
                  Da_Mode = 2;
            }
		}
		else if(strncmp(Uart_Buf,Daperiod,10) == 0)
		{
			if(Uart_Buf[11]!='\0')
			{
				Da_Period=(Uart_Buf[10]-'0')*10+(Uart_Buf[11]-'0');
			}
			else
			{
				Da_Period=(Uart_Buf[10]-'0');
			}
			
			if(Da_Period>40)
			{
				printf("too high");
			}
			else if(Da_Period<8)
			{
				printf("too low");
			}
			else
			{
				printf("ok");
				Da_Task_Period=Da_Period;
				Scheduler_Task[1].rate_ms=Da_Task_Period;
			}
		}
		else if(strncmp(Uart_Buf,Da_M,7) == 0)
		{
			if(Uart_Buf[9]!='\0')
			{
				DaMax=(Uart_Buf[7]-'0')*100+(Uart_Buf[8]-'0')*10+(Uart_Buf[9]-'0');
			}
			else if(Uart_Buf[8]!='\0')
			{
				DaMax=(Uart_Buf[7]-'0')*10+(Uart_Buf[8]-'0');
			}
			else 
			{
				DaMax=(Uart_Buf[7]-'0');
			}
			
			if(DaMax>100)
			{
				printf("too high");
			}
			else if(DaMax<30)
			{
				printf("too low");
			}
			else
			{
				printf("ok");
				Da_Max=DaMax;
			}
		}
		
		memset(Uart_Buf,0,Uart_Rx_Index);
		Uart_Rx_Index=0;
	}
}



void Timer0_Init(void)		//1毫秒@12.000MHz
{
	AUXR &= 0x7F;		//定时器时钟12T模式
	TMOD &= 0xF0;		//设置定时器模式
	TL0 = 0x18;		//设置定时初值
	TH0 = 0xFC;		//设置定时初值
	TF0 = 0;		//清除TF0标志
	TR0 = 1;		//定时器0开始计时
	ET0 = 1;				//使能定时器1中断
	EA = 1;
}


void Timer0_Isr(void) interrupt 1
{
	uwTick++;
	
	if(Uart_Rx_Flag)
		Uart_Recv_Tick++;
	
	
	
}

void Uart1_Isr(void) interrupt 4
{
	if (RI)				//检测串口1接收中断
	{
		Uart_Rx_Flag=1;
		Uart_Recv_Tick=0;
		Uart_Buf[Uart_Rx_Index++]=SBUF;
		RI = 0;			//清除串口1接收中断请求位
		if(Uart_Rx_Index>20)
		{
			Uart_Rx_Index=0;
			memset(Uart_Buf,0,20);
		}
	}
}



void main()
{
	System_Init();
	Scheduler_Init();
	Timer0_Init();
	Uart1_Init();
	
	while(1)
	{
		Scheduler_Run();
	}
}