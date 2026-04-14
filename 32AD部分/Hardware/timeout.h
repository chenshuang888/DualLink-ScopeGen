#ifndef __TIMEOUT_H
#define __TIMEOUT_H

#include "main.h"



extern uint8_t Output_Mode;//0为生成正弦波模式，1为生成三角波模式


void PWM_Init(void);
void PWM_SetCompare4(uint16_t Compare);
void Time_Proc(void);




#endif
