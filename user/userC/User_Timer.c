#include "include.h"
uint32_t g_time_count = 0;
volatile uint16_t Read_Card_Timer = 0;
volatile uint32_t Off_Rf_Delay = OFF_RF_DELAY;

/**
 * @brief 初始化TIM14定时器，配置为1ms定时中断
 * @param 无
 * @return 无
 * 
 * 该函数配置TIM14定时器产生1ms的定时中断，用于系统定时任务。
 * 定时器时钟源为APB1，通过预分频器和自动重装载值的设置实现1ms定时。
 */
void timer14_1ms_init(void)
{
	/* 定义NVIC初始化结构体和TIM基本定时器初始化结构体 */
	NVIC_InitTypeDef NVIC_InitStructure;
	TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
	
	/* 使能TIM14定时器的时钟 */
	RCC_APB1PeriphClockCmd(RCC_APB1ENR_TIM14, ENABLE);

	/* 配置TIM14基本定时参数 */
	TIM_TimeBaseStructure.TIM_Period = 999;           /* 自动重装载值，定时周期为1000个计数 */
	TIM_TimeBaseStructure.TIM_Prescaler = 7;          /* 预分频系数，实际分频值为8 */
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;     /* 向上计数模式 */
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;         /* 时钟分频因子 */
	TIM_TimeBaseInit(TIM14, &TIM_TimeBaseStructure);

	/* 清除更新中断标志位并使能更新中断 */
	TIM_ClearITPendingBit(TIM14, TIM_IT_Update);
	TIM_ITConfig(TIM14, TIM_IT_Update, ENABLE);

	/* 配置NVIC中断控制器 */
	NVIC_InitStructure.NVIC_IRQChannel = TIM14_IRQn;                /* TIM14中断通道 */
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;                 /* 使能中断通道 */
	NVIC_InitStructure.NVIC_IRQChannelPriority = 2;                 /* 设置中断优先级为2 */
	NVIC_Init(&NVIC_InitStructure);

	/* 使能TIM14定时器 */
	TIM_Cmd(TIM14, ENABLE);
}

/**
 * @brief TIM14定时器中断服务函数
 * @details 处理TIM14定时器的更新中断，实现系统时间计数、LED控制、
 *          天线自动关闭等功能。在中断处理过程中会关闭全局中断以保护
 *          关键变量操作的原子性。
 * @param 无
 * @return 无
 */
void TIM14_IRQHandler(void)
{
	TIM_ClearITPendingBit(TIM14, TIM_IT_Update);
	
	// 关闭全局中断以保护关键变量操作的原子性
	__disable_irq();
	g_time_count++;

	// LED闪烁时间递减控制
	if (g_led_lighting_ms) // LED闪烁时间
	{
		g_led_lighting_ms--;
	}
	LED_Function(); // LED闪烁

	/*10分钟自动关天线*/
	// 天线关闭延时递减控制
	if (Off_Rf_Delay)
	{
		Off_Rf_Delay--;
	}

	// 读卡器定时器递减
	if (Read_Card_Timer)
		Read_Card_Timer--;
		
	// 重新开启全局中断
	__enable_irq();
}

void timer3_100us_init(void)
{
	TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure; // 基本参数配置
	NVIC_InitTypeDef NVIC_InitStructure;
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);

	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseStructure.TIM_Period = 99; // 100 us
	TIM_TimeBaseStructure.TIM_Prescaler = 7;
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure);

	TIM_ClearITPendingBit(TIM3, TIM_IT_Update);
	TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE); // 使能更新中断（溢出）
	NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPriority = 3;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);
	// TIM3 enable counter
	TIM_Cmd(TIM3, ENABLE);
}
void TIM3_IRQHandler(void)
{
	TIM_ClearITPendingBit(TIM3, TIM_IT_Update);
}
