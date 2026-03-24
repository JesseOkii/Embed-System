#include "adc.h"
#include "delay.h"

void Adc_Init(void)
{ 	
	ADC_InitTypeDef ADC_InitStructure; 
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_ADC1, ENABLE);

	RCC_ADCCLKConfig(RCC_PCLK2_Div6); // 设置ADC分频因子6 72M/6=12, ADC最大时间不能超过14M

	// PA1 电位器, PA2 光敏传感器
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_2;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;		// 模拟输入
	GPIO_Init(GPIOA, &GPIO_InitStructure);	

	ADC_DeInit(ADC1);  // 复位ADC1

	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;	// 独立工作模式
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;		// 单通道模式
	ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;	// 单次转换模式
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;	// 软件触发
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;	// 数据右对齐
	ADC_InitStructure.ADC_NbrOfChannel = 1;	            // 顺序进行规则转换的ADC通道的数目
	ADC_Init(ADC1, &ADC_InitStructure);

	ADC_Cmd(ADC1, ENABLE); // 使能指定的ADC1
	
	ADC_ResetCalibration(ADC1);	            // 使能复位校准  
	while(ADC_GetResetCalibrationStatus(ADC1));	// 等待复位校准结束
	
	ADC_StartCalibration(ADC1);	            // 开启AD校准
	while(ADC_GetCalibrationStatus(ADC1));	    // 等待校准结束
}		  

// 获得ADC值 (ch: 通道值 1或2)
u16 Get_Adc(u8 ch)   
{
	ADC_RegularChannelConfig(ADC1, ch, 1, ADC_SampleTime_239Cycles5 );	
	ADC_SoftwareStartConvCmd(ADC1, ENABLE);		// 使能指定的ADC1的软件转换启动功能	
	while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC )); // 等待转换结束
	return ADC_GetConversionValue(ADC1);	// 返回最近一次ADC1规则组的转换结果
}

// 多次测量求平均，提高精度
u16 Get_Adc_Average(u8 ch,u8 times)
{
	u32 temp_val=0;
	u8 t;
	for(t=0;t<times;t++)
	{
		temp_val+=Get_Adc(ch);
		delay_ms(5);
	}
	return temp_val/times;
}


