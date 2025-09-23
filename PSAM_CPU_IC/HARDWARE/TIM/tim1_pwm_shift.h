////////////////////////////////////////////////////////////////////////////////
/// @file    tim1_pwm_shift.h
/// @author  AE TEAM
/// @brief   THIS FILE PROVIDES ALL THE SYSTEM FIRMWARE FUNCTIONS.
////////////////////////////////////////////////////////////////////////////////
/// @attention
///
/// THE EXISTING FIRMWARE IS ONLY FOR REFERENCE, WHICH IS DESIGNED TO PROVIDE
/// CUSTOMERS WITH CODING INFORMATION ABOUT THEIR PRODUCTS SO THEY CAN SAVE
/// TIME. THEREFORE, MINDMOTION SHALL NOT BE LIABLE FOR ANY DIRECT, INDIRECT OR
/// CONSEQUENTIAL DAMAGES ABOUT ANY CLAIMS ARISING OUT OF THE CONTENT OF SUCH
/// HARDWARE AND/OR THE USE OF THE CODING INFORMATION CONTAINED HEREIN IN
/// CONNECTION WITH PRODUCTS MADE BY CUSTOMERS.
///
/// <H2><CENTER>&COPY; COPYRIGHT MINDMOTION </CENTER></H2>
////////////////////////////////////////////////////////////////////////////////


// Define to prevent recursive inclusion  --------------------------------------
#ifndef __TIM1_PWM_SHIFT_C__H
#define __TIM1_PWM_SHIFT_C__H
#include "hal_conf.h"
#include  "stdio.h"

void TIM1_GPIO_Init(void);
void TIM1_PWM_Shift_Init(u16 arr, u16 psc);

/*PSAM*/
int PSAM_Init(void);
void PSAM_GPIO_Config(void);
void PSAM_UART2_Init(void);
void PSAM_Reset(void);
int PSAM_SendAPDU(uint8_t *buf, uint8_t len);
int PSAM_RecvResp(uint8_t *buf, uint8_t maxlen);
void PSAM_Test(void);
int PSAMDataExchangeCheck(unsigned char *ptCmd);

/// @}


/// @}

/// @}


////////////////////////////////////////////////////////////////////////////////
#endif
////////////////////////////////////////////////////////////////////////////////
