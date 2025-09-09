#ifndef __USER_GPIO_H
#define __USER_GPIO_H
#include "include.h"

/*LED*/
#define LED_OFF() GPIO_SetBits(GPIOA, GPIO_Pin_11)
#define LED_ON() GPIO_ResetBits(GPIOA, GPIO_Pin_11)
extern uint32_t g_led_lighting_ms; // LED…¡À∏ ±º‰
void USER_LED_Init(void);
void set_led_lighting_ms(uint32_t ms);
void LED_Function(void);

/*PSAM*/
int PSAM_Init(void);
void PSAM_GPIO_Config(void);
void PSAM_UART2_Init(void);
void PSAM_Reset(void);
int PSAM_SendAPDU(uint8_t *buf, uint8_t len);
int PSAM_RecvResp(uint8_t *buf, uint8_t maxlen);
void PSAM_Test(void);
int PSAMDataExchangeCheck(unsigned char *ptCmd);

/*USER_GPIO*/
void USER_GPIO_Init(void);
#endif
