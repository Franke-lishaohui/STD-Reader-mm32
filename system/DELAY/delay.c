#include "delay.h"


static volatile uint32_t fac_us = 0;
static volatile uint32_t fac_ms = 0;
void delay_Init(void)
{
	
//	48000000
	SysTick_CLKSourceConfig(SysTick_CLKSource_EXTCLK);	//8分频  48000000/8	= 6MHz 也就是说 1秒钟6000000次 1ms6000次 1us6次
	fac_us = 1;//(48000000/8000000)/6;									//48000000/8000000	=	6	1us
	fac_ms = fac_us*1000;
}
void delay_us(uint32_t nus)
{		
	uint32_t temp;	    	 
	SysTick->LOAD=nus*fac_us; 					//时间加载	  		 
	SysTick->VAL=0x00;        					//清空计数器
	SysTick->CTRL|=SysTick_CTRL_ENABLE_Msk ;	//开始倒数	  
	do
	{
		temp=SysTick->CTRL;
	}while((temp&0x01)&&!(temp&(1<<16)));		//等待时间到达   
	SysTick->CTRL&=~SysTick_CTRL_ENABLE_Msk;	//关闭计数器
	SysTick->VAL =0X00;      					 //清空计数器	 
}
void delay_ms(uint32_t count)
{
	uint32_t temp;		   
	SysTick->LOAD=(uint32_t)count*fac_ms;//时间加载(SysTick->LOAD为24bit)
	SysTick->VAL =0x00;							//清空计数器
	SysTick->CTRL|=SysTick_CTRL_ENABLE_Msk ;	//开始倒数  
	do
	{
		temp=SysTick->CTRL;
	}while((temp&0x01)&&!(temp&(1<<16)));		//等待时间到达   
	SysTick->CTRL&=~SysTick_CTRL_ENABLE_Msk;	//关闭计数器
	SysTick->VAL =0X00;  
}
