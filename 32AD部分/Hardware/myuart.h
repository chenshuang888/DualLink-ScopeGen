#ifndef __MYUART_H
#define __MYUART_H

#include "main.h"

int my_printf(USART_TypeDef *huart, const char *format, ...);
void Uart_Send_Proc(void);
void uart_task(void);
void My_Uart_Init(void);
void USART1_Init(void);

void uart_task(void);
extern uint16_t index_01;
extern uint8_t  uart_rx_buffer[128];

#endif
