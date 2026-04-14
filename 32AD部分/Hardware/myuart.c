#include "myuart.h"

#include "stdlib.h"
#include "stdarg.h"
#include "string.h"
#include "stdio.h"

#define UART_TIMEOUT_MS 10
#define HAL_MAX_DELAY  100

uint8_t  uart_rx_buffer[128];
uint32_t uart_rx_ticks;
uint16_t uart_rx_index;
uint16_t index_01;



void USART1_Init(void) {
    // 1. 开启时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1 | RCC_APB2Periph_GPIOA, ENABLE);

    // 2. 配置GPIO
    GPIO_InitTypeDef GPIO_InitStruct;
    
    // TX (PA9) - 复用推挽输出
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);
    
    // RX (PA10) - 浮空输入
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    // 3. 配置USART1
    USART_InitTypeDef USART_InitStruct;
    USART_InitStruct.USART_BaudRate = 115200;
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits = USART_StopBits_1;
    USART_InitStruct.USART_Parity = USART_Parity_No;
    USART_InitStruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_Init(USART1, &USART_InitStruct);

    // 4. 使能USART1
    USART_Cmd(USART1, ENABLE);
	
	// 使能接收中断
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

    // 配置NVIC
    NVIC_InitTypeDef NVIC_InitStruct;
    NVIC_InitStruct.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
}


void USART1_IRQHandler(USART_TypeDef *huart)
{
	// 1. 核对身份：是 USART1 的快递员吗？
	if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
	{
        // 2. 更新收货时间：记录下当前时间
		uart_rx_ticks = uwtick;
		uart_rx_buffer[uart_rx_index]=USART_ReceiveData(USART1);
		index_01++;
		
        // 3. 货物入库：将收到的字节放入缓冲区（HAL库已自动完成）
        //    并增加计数器
        //    (注意：实际入库由 HAL_UART_Receive_IT 触发，这里只更新计数)
		uart_rx_index++;
        // 4. 准备下次收货：再次告诉硬件，我还想收一个字节
		USART_ClearITPendingBit(USART1, USART_IT_RXNE);
	}
}

void uart_task(void)
{
    // 1. 检查货架：如果计数器为0，说明没货或刚处理完，休息。
	if (uart_rx_index == 0)
		return;

    // 2. 检查手表：当前时间 - 最后收货时间 > 规定的超时时间？
	if (uwtick - uart_rx_ticks > UART_TIMEOUT_MS) // 核心判断
	{
        // --- 3. 超时！开始理货 --- 
        // "uart_rx_buffer" 里从第0个到第 "uart_rx_index - 1" 个
        // 就是我们等到的一整批货（一帧数据）
		
		my_printf(USART1, "uart data: %s\r\n", uart_rx_buffer);
		uart_rx_buffer[uart_rx_index]='\0';
        // (在这里加入你自己的处理逻辑，比如解析命令控制LED)
		if(strcmp((char *)uart_rx_buffer,"led on")==0)
		{
			LED1_Turn();
		}
        // --- 理货结束 --- 

		// 4. 清理现场：把处理完的货从货架上拿走，计数器归零
		memset(uart_rx_buffer, 0, uart_rx_index);
		uart_rx_index = 0;
	}
    // 如果没超时，啥也不做，等下次再检查
}


/**
  * @brief  通过USART发送数据（标准库实现）
  * @param  USARTx: USART外设（如USART1、USART2等）
  * @param  pData: 待发送数据的指针（uint8_t类型）
  * @param  Size: 数据长度（字节数）
  * @param  Timeout: 超时时间（毫秒）
  * @retval 状态：0-成功，1-超时，2-忙状态
  */
uint8_t UART_Transmit(USART_TypeDef* USARTx, const uint8_t* pData, uint16_t Size, uint32_t Timeout) {
    uint32_t tickstart = 0;
    uint16_t remaining = Size;

    // 检查参数有效性
    if (pData == NULL || Size == 0) {
        return 1; // 参数错误
    }

    // 检查UART是否就绪（简化版，实际需根据应用状态机设计）
    if ((USARTx->SR & USART_SR_TXE) == 0) {
        return 2; // 忙状态
    }

    // 记录起始时间（需实现HAL_GetTick或等效函数）
    tickstart = uwtick; // 假设已实现获取系统tick的函数

    // 循环发送数据
    while (remaining > 0) {
        // 等待发送缓冲区空（TXE标志）
        if ((USARTx->SR & USART_SR_TXE) == 0) {
            // 检查超时
            if (Timeout != HAL_MAX_DELAY) {
                if ((uwtick - tickstart) >= Timeout) {
                    return 1; // 超时
                }
            }
            continue;
        }

        // 写入数据到DR寄存器
        USARTx->DR = (*pData & 0xFF);
        pData++;
        remaining--;
    }

    // 等待传输完成（TC标志）
    while ((USARTx->SR & USART_SR_TC) == 0) {
        if (Timeout != HAL_MAX_DELAY) {
            if ((uwtick - tickstart) >= Timeout) {
                return 1; // 超时
            }
        }
    }

    return 0; // 成功
}


int my_printf(USART_TypeDef *huart, const char *format, ...)
{
	char buffer[512];
	va_list arg;
	int len;
	// 初始化可变参数列表
	va_start(arg, format);
	len = vsnprintf(buffer, sizeof(buffer), format, arg);
	va_end(arg);
	UART_Transmit(huart, (uint8_t *)buffer, (uint16_t)len, 0xFF);
	return len;
}

void Uart_Send_Proc(void)
{
	static uint16_t Pre_Ad;
	rt_ringbuffer_get(&Ad_ringbuffer,&Pre_Ad,2);
	
	my_printf(USART1, "%d\r\n", Pre_Ad);
}

