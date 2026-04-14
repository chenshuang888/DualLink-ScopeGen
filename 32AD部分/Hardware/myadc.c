#include "myadc.h"

#define FILTER_WINDOW_SIZE  18  // 滑动窗口大小

uint16_t AD_Value[256];  // DMA环形缓冲区

struct rt_ringbuffer Ad_ringbuffer;
uint16_t filtered_buffer[256];


/**
  * 函    数：AD初始化
  * 参    数：无
  * 返 回 值：无
  */
void AD_Init(void)
{
    /*开启时钟*/
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);    //开启ADC1的时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);   //开启GPIOA的时钟
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);      //开启DMA1的时钟
    
    /*设置ADC时钟*/
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);                       //选择时钟6分频，ADCCLK = 72MHz / 6 = 12MHz
    
    /*GPIO初始化*/
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;               //仅初始化PA0引脚
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);                  //将PA0引脚初始化为模拟输入
    
    /*规则组通道配置*/
    ADC_RegularChannelConfig(ADC1, ADC_Channel_0, 1, ADC_SampleTime_55Cycles5);    //仅配置通道0
    
    /*ADC初始化*/
    ADC_InitTypeDef ADC_InitStructure;
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;                    //独立模式
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;                //右对齐
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;   //软件触发
    ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;                    //连续转换
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;                         //禁用扫描模式（单通道）
    ADC_InitStructure.ADC_NbrOfChannel = 1;                               //通道数为1
    ADC_Init(ADC1, &ADC_InitStructure);
    
    /*DMA初始化*/
    DMA_InitTypeDef DMA_InitStructure;
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&ADC1->DR;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_HalfWord;
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)AD_Value;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_HalfWord;
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;
    DMA_InitStructure.DMA_BufferSize = 1;                                //缓冲区大小为1（单通道）
    DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;
    DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;
    DMA_InitStructure.DMA_Priority = DMA_Priority_Medium;
    DMA_Init(DMA1_Channel1, &DMA_InitStructure);
	
    /*DMA和ADC使能*/
    DMA_Cmd(DMA1_Channel1, ENABLE);
    ADC_DMACmd(ADC1, ENABLE);
    ADC_Cmd(ADC1, ENABLE);
    
    /*ADC校准*/
    ADC_ResetCalibration(ADC1);
    while (ADC_GetResetCalibrationStatus(ADC1) == SET);
    ADC_StartCalibration(ADC1);
    while (ADC_GetCalibrationStatus(ADC1) == SET);
    
    /*ADC触发*/
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
}



void Adc_Proc(void)
{
    static uint16_t window[FILTER_WINDOW_SIZE] = {0};
    static uint16_t index = 0;
    uint32_t sum = 0;

    /* 更新滑动窗口 */
    window[index] = AD_Value[0];  // 由于DMA BufferSize=1，直接取最新值
    index = (index + 1) % FILTER_WINDOW_SIZE;

    /* 计算均值 */
    for (uint16_t i = 0; i < FILTER_WINDOW_SIZE; i++)
    {
        sum += window[i];
    }

    uint16_t filtered_value = (uint16_t)(sum / FILTER_WINDOW_SIZE);
    OLED_ShowNum(3,1,filtered_value,5);
    /* 存储滤波后的数据 */
    if (rt_ringbuffer_put(&Ad_ringbuffer, &filtered_value, 2) != 1)
    {
        /* 缓冲区满，可增加错误处理 */
    }
}

