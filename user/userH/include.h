#ifndef __INCLUDE_H
#define __INCLUDE_H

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
#include "mm32_reg.h"

#include "User_Card.h"
#include "User_FLASH.h"
#include "User_Gpio.h"
#include "User_IAP.h"
#include "User_Spi.h"
#include "User_Timer.h"
#include "User_Uart.h"
#include "command.h"
#include "cpu_app.h"
#include "cpu_card.h"
#include "delay.h"
#include "fm175xx.h"
#include "mifare_card.h"
#include "type_a.h"
#include <stdlib.h>
#include <string.h>

#define ONLY_CPU 0 // 只读cpu
#define IWDG_WD 1  // 看门狗
#define WG 1       // 韦根
#define KEY 1      // 按键
#define Feed_IDOG() IWDG_ReloadCounter()
#define USER_OK 0
#define USER_ERROR 1
extern uint8_t g_CPU_card_rats; // CPU卡RATS标志
#endif
