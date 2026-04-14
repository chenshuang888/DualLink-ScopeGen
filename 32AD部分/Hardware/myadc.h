#ifndef __MYADC_H
#define __MYADC_H

#include "main.h"

void AD_Init(void);
extern uint16_t filtered_buffer[256];
extern struct rt_ringbuffer Ad_ringbuffer;
void Adc_Proc(void);


#endif
