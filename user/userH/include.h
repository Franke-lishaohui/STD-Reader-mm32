#ifndef __INCLUDE_H
#define __INCLUDE_H

#include "mm32_reg.h"
#include "hal_adc.h"
#include "hal_crc.h"
#include "hal_dbg.h"
#include "hal_exti.h"
#include "hal_flash.h"
#include "hal_gpio.h"
#include "hal_i2c.h"
#include "hal_iwdg.h"
#include "hal_misc.h"
#include "hal_pwr.h"
#include "hal_rcc.h"
#include "hal_spi.h"
#include "hal_tim.h"
#include "hal_uart.h"
#include "hal_uid.h"
#include "hal_ver.h"
#include "hal_wwdg.h"

#define ONLY_CPU	0		//只读cpu
#define IWDG_WD	1		//看门狗
#define WG 1				//韦根
#define KEY	1				//按键
#define Feed_IDOG()		IWDG_ReloadCounter()	
#define USER_OK 		0
#define USER_ERROR	1
extern uint32_t bytes_to_uint32_le(const uint8_t aa[4]);
extern void uint32_to_bytes_le(uint32_t val, uint8_t aa[4]);
#endif
