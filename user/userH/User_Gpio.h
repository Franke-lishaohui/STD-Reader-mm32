#ifndef __USER_GPIO_H
#define __USER_GPIO_H
#include "include.h"
/*LED*/
/*总线时钟*/
#define RCC_LED_BLUE		RCC_AHBPeriph_GPIOA
/*控制引脚*/
#define GPIO_LED_BLUE		GPIOA
#define Pin_LED_BLUE		GPIO_Pin_13
/*点亮LED*/
#define LED_BLUE_ON()			GPIO_SetBits(GPIO_LED_BLUE,Pin_LED_BLUE)
/*熄灭LED*/
#define LED_BLUE_OFF()		GPIO_ResetBits(GPIO_LED_BLUE,Pin_LED_BLUE)

void USER_LED_Init(void);//LED初始化
extern void LED_RED(void);//红色LED
extern void LED_WHITE(void);//白色LED
extern void LED_BLUE(void);//蓝色LED
extern void LED_CLOSE(void);//关闭LED

/*蜂鸣器*/
#define BUZZER_ON()		GPIO_SetBits(GPIOA,GPIO_Pin_11);  
#define BUZZER_OFF()		GPIO_ResetBits(GPIOA,GPIO_Pin_11); 
void USER_BUZZER_Init(void);
extern void Buzzer_Function(void);

#define TIPS_MODE_NULL			 0x00
/*长鸣*/
#define TIPS_MODE_YOWL			 0x01
/*刷卡成功*/
extern volatile uint8_t Tips_mode_ok;
#define TIPS_MODE_CARD_OK		 0x04
#define TIPS_MODE_TIMER_OK	 50//timer用于读头自身鸣叫，不用于command函数
/*刷卡失败*/
#define TIPS_MODE_CARD_ERR	 0x05
#define TIPS_TIMER_CARD_ERR	 70

extern volatile uint8_t KEY_VOICED;

#define	TIPS_KEY_VOICED			 0x11
#define TIPS_KEY_NO_VOICED	 0x10

/*普通按键按下*/
#define TIPS_MODE_KEY_USUAL	 0x0E
#define TIPS_TIMER_KEY_USUAL 13
/*完成按键按下*/
#define	TIPS_MODE_KEY_DONE	 0x0F
#define	TIPS_TIMER_KEY_DONE	 100
/*设置地址*/
#define	TIPS_MODE_SET_ADDR	 0xFF
#define TIPS_TIMER_SET_ADDR	 50

typedef struct{
	uint8_t mode;//模式
	volatile uint32_t Timer;
}TIPS;//蜂鸣器，LED提示
extern TIPS USER_TIPS;
extern uint8_t gt_tip_running; //提示运行标志
extern uint8_t verify_flag; // 定义标志

#define WG_LED_NULL 		0
#define WG_LED_START		1
#define WG_LED_END  		2	
typedef struct{
	uint8_t mode;//模式
	uint8_t TIPS_mode;
 	uint32_t Timer;
}WG_LED;
extern WG_LED WG_Led;
extern void WG_LED_Init(void);
extern void Verify_Success(void);
extern void VerifySucced(void); // 读卡成功后控制灯的闪烁
extern void USER_GPIO_Init(void);
extern void set_tip_timer(uint8_t mode, uint32_t timer);
#endif
