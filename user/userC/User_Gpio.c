#include "User_Gpio.h"
#include "User_Uart.h"
#include "delay.h"
#include "include.h"
/*GPIO初始化*/

TIPS USER_TIPS;

volatile uint8_t Tips_mode_ok; // 成功提示时控制蓝灯灭一下
uint8_t gt_tip_running = 0;	   // 提示运行标志

WG_LED WG_Led;
volatile uint8_t KEY_VOICED = TIPS_KEY_VOICED; // 按键提示音开关
void USER_GPIO_Init(void)
{
	USER_LED_Init();
	USER_BUZZER_Init();
	WG_LED_Init();
}
/**********************************************LED相关函数****************************************************/
/*LED初始化*/
void USER_LED_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_AHBPeriphClockCmd(/*RCC_LED_RED|*/ RCC_LED_BLUE /*|RCC_LED_WHITE*/, ENABLE);

	GPIOA->AFRL = (GPIOA->AFRL & 0xFFFFFFFF);
	GPIOA->AFRH = (GPIOA->AFRH | 0x0FF00000); //  PA14:SWCLK, PA13:PSWDIO

	GPIO_InitStructure.GPIO_Pin = Pin_LED_BLUE | GPIO_Pin_14;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIO_LED_BLUE, &GPIO_InitStructure);

	LED_BLUE();
    
    // 按键芯片上电
    GPIO_ResetBits(GPIOA,GPIO_Pin_14);
    
}

void LED_BLUE(void) // 蓝色LED
{
	LED_BLUE_ON();
}
void LED_CLOSE(void) // 关闭LED
{
	LED_BLUE_OFF();
}
/******************************************蜂鸣器相关函数*******************************************************/
void USER_BUZZER_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;

	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA, ENABLE);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure); // 初始化GPIO

	BUZZER_OFF();

	set_tip_timer(TIPS_MODE_YOWL, 50); // 开机鸣叫 500ms
}
/*****************************************************************************************
**  函数名称：Buzzer_Function
**  函数作用：
**  入口参数：
**  返回值：
******************************************************************************************/
void Buzzer_Function(void)
{
	switch (USER_TIPS.mode)
	{
	case TIPS_MODE_YOWL: // 长鸣
		LED_BLUE();
		if (USER_TIPS.Timer / 10)
		{
			BUZZER_ON(); // 蜂鸣器鸣叫
		}
		else
		{
			BUZZER_OFF(); // 蜂鸣器停止鸣叫
			USER_TIPS.mode = TIPS_MODE_NULL;
		}
		break;
	case TIPS_MODE_CARD_OK: // 刷卡成功，长鸣

		if (USER_TIPS.Timer)
		{
			if ((USER_TIPS.Timer / 10) == Tips_mode_ok || (USER_TIPS.Timer / 10) == 1)
				LED_CLOSE();
			else
				LED_BLUE();
			BUZZER_ON(); // 蜂鸣器鸣叫
		}
		else
		{
			LED_BLUE();
			BUZZER_OFF(); // 蜂鸣器停止鸣叫
			USER_TIPS.mode = TIPS_MODE_NULL;
		}
		break;

	case TIPS_MODE_CARD_ERR: // 刷卡失败
		if (USER_TIPS.Timer / 10)
		{
			if ((USER_TIPS.Timer / 10) % 2 == 0)
			{
				LED_BLUE();
				BUZZER_ON(); // 蜂鸣器
			}
			else
			{
				LED_CLOSE();
				BUZZER_OFF(); // 蜂鸣器停止鸣叫
			}
		}
		else
		{
			LED_BLUE();
			BUZZER_OFF(); // 蜂鸣器停止鸣叫
			USER_TIPS.mode = TIPS_MODE_NULL;
		}
		break;

		/*普通按键按下*/
	case TIPS_MODE_KEY_USUAL:
		if (KEY_VOICED != TIPS_KEY_NO_VOICED)
		{
			if (USER_TIPS.Timer)
			{
				LED_CLOSE();
				BUZZER_ON();
			}
			else
			{
				LED_BLUE();
				BUZZER_OFF();
				USER_TIPS.mode = TIPS_MODE_NULL;
			}
		}
		break;
	/*WG发送后门控板无回应*/
	case TIPS_MODE_KEY_DONE:
		if (USER_TIPS.Timer / 10)
		{
			LED_CLOSE();
			BUZZER_ON();
		}
		else
		{
			LED_BLUE();
			BUZZER_OFF();
			USER_TIPS.mode = TIPS_MODE_NULL;
		}
		break;

	/*设置地址*/
	case TIPS_MODE_SET_ADDR:
		if (USER_TIPS.Timer / 10)
		{
			LED_BLUE();
			BUZZER_ON();
		}
		else
		{
			LED_CLOSE();
			BUZZER_OFF();
			USER_TIPS.mode = TIPS_MODE_NULL;
		}
		break;

	default:
		break;
	}
}

void WG_LED_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_AHBPeriphClockCmd(RCC_AHBENR_GPIOB, ENABLE);

	GPIO_StructInit(&GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

}

void Verify_Success(void) // 读卡成功后控制灯的闪烁
{
	unsigned int i = 1;
	uint32_t Tem = 0; //
	char Flag = 0;

	for (i = 0; i < 0x2000; i++)
	{
		if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_0))
		{
			Tem = Flag;
		}
		else
		{
			Flag = Tem + 1;
		}
		if (Flag >= 3)
		{
			break;
		}
	}
	/*成功*/
	if (Flag == 3)
	{
		set_tip_timer(TIPS_MODE_CARD_OK, TIPS_MODE_TIMER_OK);
	}
	/*失败*/
	if (Flag == 2)
	{
		set_tip_timer(TIPS_MODE_CARD_ERR, TIPS_TIMER_CARD_ERR);
	}

	/*无响应*/
	if (Flag == 0)
	{
		set_tip_timer(TIPS_MODE_KEY_DONE, 50);
	}
}

uint8_t verify_flag = 0; // 定义标志
void VerifySucced(void) // 读卡成功后控制灯的闪烁
{
	// verify_flag = 1;
	Verify_Success();
}

void set_tip_timer(uint8_t mode, uint32_t timer)
{
	// 设置提示时间
	if (!gt_tip_running)
	{
		USER_TIPS.mode = mode;	 // 设置提示模式
		USER_TIPS.Timer = timer; // 设置提示时间
		gt_tip_running = 1;		 // 设置提示运行标志
	}
}
