#include "main.h"

int main(void)
{
	/*模块初始化*/
	SysTick_Init();
	OLED_Init();		//OLED初始化
	Key_Init();
	LED_Init();
	scheduler_init();
	my_system_init();
	USART1_Init();
	rt_ringbuffer_init(&Ad_ringbuffer,filtered_buffer,256);
	AD_Init();
	
	
	while (1)
	{
		OLED_ShowNum(1,1,uwtick ,5);
		OLED_ShowString(2,1,(char *)uart_rx_buffer);
		scheduler_run();
		uart_task();
	}
}

