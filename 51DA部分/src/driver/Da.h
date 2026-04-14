#include <STC15F2K60S2.H>


void Da_Proc(void);

extern unsigned char Da_Mode;//0为生成正弦波，1为生成三角波，2为生成方波
extern unsigned char Da_Max;//从30到100变化