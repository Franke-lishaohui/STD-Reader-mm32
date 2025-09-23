#ifndef __TIM14_IRQ_H
#define __TIM14_IRQ_H

// Files includes
#include <string.h>

#include "hal_conf.h"
#include "mm32_device.h"

#define OFF_RF_DELAY 600000 // 600000*1ms=600s
#define READ_CARD_TIME 2000

extern __IO uint32_t Off_Rf_Delay;
extern __IO uint32_t g_time_count;
extern __IO uint16_t Read_Card_Timer;

extern void timer14_1ms_init(void);
#endif
