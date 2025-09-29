////////////////////////////////////////////////////////////////////////////////
/// @file    uart_txrx_interrupt.h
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


// Define to prevent recursive inclusion
#ifndef __UART_TXRX_INTERRUPT_H
#define __UART_TXRX_INTERRUPT_H
// Files includes
#include "hal_conf.h"
#include  "stdio.h"
#include "string.h"

//#define UART1_BAUDRATE      (9600)
#define UART1_BAUDRATE      (9600)

//#define UART1_MAX_RECV_LEN  64
#define UART1_MAX_RECV_LEN  64

//extern uint16_t gUART1_RxCnt;
extern uint16_t gUART1_RxCnt;

//extern volatile uint8_t gUART1_RxFlag;
extern volatile uint8_t gUART1_RxFlag;

//extern u8 gUART1_RxBuf[UART1_MAX_RECV_LEN]; //接收缓冲,最大64个字节.
extern u8 gUART1_RxBuf[UART1_MAX_RECV_LEN]; //接收缓冲,最大64个字节.

//void UART1_GPIO_Init(void);
void UART2_GPIO_Init(void);

//void UART1_NVIC_Init(u32 baudrate);
void UART1_NVIC_Init(u32 baudrate);

void UART_Send_Byte(UART_TypeDef* uart,u8 data);
void UART_SendString(UART_TypeDef* uart,s8* str);
void UART_Send_Group(UART_TypeDef* uart,u8* buf, u16 len);


/// @}


/// @}

/// @}


////////////////////////////////////////////////////////////////////////////////
#endif
////////////////////////////////////////////////////////////////////////////////
