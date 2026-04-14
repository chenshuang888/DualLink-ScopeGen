#include "scheduler.h"


typedef struct {
    void (*task_func)(void);  // 任务函数指针
    uint32_t rate_ms;         // 执行周期（毫秒）
    uint32_t last_run;        // 上次执行时间
} scheduler_task_t;


uint8_t task_num;

static scheduler_task_t scheduler_task[] =
{
    {Led_Proc, 200, 0},    // LED控制任务：周期200ms
    {Key_Proc, 20, 0},   // 按键扫描任务：周期20ms
	{Uart_Send_Proc,2,0},     //串口发送任务：周期500ms
	{Adc_Proc,2,0}
};


void scheduler_init(void)
{
	task_num=sizeof(scheduler_task) / sizeof(scheduler_task_t);
}

void scheduler_run(void)
{
	// 遍历任务数组中的所有任务
    for (uint8_t i = 0; i < task_num; i++)
    {
        // 获取当前的系统时间（毫秒）
        uint32_t now_time = uwtick;

        // 检查当前时间是否达到任务的执行时间
        if (now_time >= scheduler_task[i].rate_ms + scheduler_task[i].last_run)
        {
            // 更新任务的上次运行时间为当前时间
            scheduler_task[i].last_run = now_time;

            // 执行任务函数
            scheduler_task[i].task_func();
        }
    }
}
