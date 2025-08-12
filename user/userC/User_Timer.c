#include "User_Timer.h"
#include "User_FLASH.h"
#include "User_Gpio.h"
#include "User_Uart.h"
volatile uint16_t addr_timer = 0; // 设置地址结束延时
uint8_t addr_timer_on_off = ADDR_TIMER_OFF;
uint32_t g_time_count = 0;
volatile uint16_t Read_Card_Timer = 0;

// 设置地址刷卡间隔
volatile uint16_t Set_Addr_Interval = 0;
volatile uint32_t Off_Rf_Delay = OFF_RF_DELAY;

void timer14_1ms_init(void)
{
	NVIC_InitTypeDef NVIC_InitStructure;
	TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
	RCC_APB1PeriphClockCmd(RCC_APB1ENR_TIM14, ENABLE);

	TIM_TimeBaseStructure.TIM_Period = 999;
	TIM_TimeBaseStructure.TIM_Prescaler = 7;
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseInit(TIM14, &TIM_TimeBaseStructure);

	TIM_ClearITPendingBit(TIM14, TIM_IT_Update);
	TIM_ITConfig(TIM14, TIM_IT_Update, ENABLE);

	NVIC_InitStructure.NVIC_IRQChannel = TIM14_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPriority = 2;
	NVIC_Init(&NVIC_InitStructure);

	TIM_Cmd(TIM14, ENABLE);
}

void TIM14_IRQHandler(void)
{
	static uint16_t timer_num = 0;
	TIM_ClearITPendingBit(TIM14, TIM_IT_Update);
	timer_num++;
	g_time_count++;

	/*10分钟自动关天线*/
	if (Off_Rf_Delay != 0)
	{
		Off_Rf_Delay--;
	}

	if (Set_Addr_Interval)
	{
		Set_Addr_Interval--;
	}

	/*485寻卡结束后读头自主寻卡间隔时间*/
	if (Read_Card_Timer)
	{
		Read_Card_Timer--;
	}
	/*设置地址*/
	if (addr_timer_on_off == ADDR_TIMER_ON && AddWriteFlag == ADDWRITE_START)
	{
		if (addr_timer)
		{
			addr_timer--;
		}
		else
		{
			AddWriteFlag = ADDWRITE_END;
			addr_timer_on_off = ADDR_TIMER_OFF;
		}
	}

	if (timer_num >= 10)
	{
		timer_num = 0;
		if (USER_TIPS.Timer > 0)
		{
			if (USER_TIPS.Timer > 100)
			{
				USER_TIPS.Timer = 100;
			}
			USER_TIPS.Timer--;
		}
		else
		{
			gt_tip_running = 0; // 提示结束
		}
	}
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
	Buzzer_Function();
}
