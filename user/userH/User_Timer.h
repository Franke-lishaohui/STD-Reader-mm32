#ifndef __USER_TIMER_H
#define __USER_TIMER_H
#include "include.h"
#define OFF_RF_DELAY 600000
extern volatile uint32_t Off_Rf_Delay;

#define READ_CARD_TIME 2000
extern uint32_t g_time_count;
extern volatile uint16_t Read_Card_Timer;

extern void timer14_1ms_init(void);
extern void timer3_100us_init(void);

#endif
