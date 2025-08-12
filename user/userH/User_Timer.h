#ifndef __USER_TIMER_H
#define __USER_TIMER_H
#include "include.h"
#define OFF_RF_DELAY 600000
extern volatile uint32_t Off_Rf_Delay;

#define ADDR_TIMER_OFF 0
#define ADDR_TIMER_ON 1
#define ADDR_TINER 5000

extern volatile uint16_t addr_timer;
extern uint8_t addr_timer_on_off;
extern volatile uint16_t Set_Addr_Interval;
extern uint32_t g_time_count;

#define READ_CARD_TIME 2000
extern volatile uint16_t Read_Card_Timer;

extern void timer14_1ms_init(void);
extern void timer3_100us_init(void);
void timer1_1ms_init(void);

#endif
