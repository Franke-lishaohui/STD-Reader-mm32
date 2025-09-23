////////////////////////////////////////////////////////////////////////////////
/// @file    uart.h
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
#ifndef __UART_H
#define __UART_H
// Files includes
#include "mm32_device.h"
#include "stdio.h"

////////////////////////////////////////////////////////////////////////////////
/// @defgroup MM32_Example_Layer
/// @brief MM32 Example Layer
/// @{

////////////////////////////////////////////////////////////////////////////////
/// @defgroup MM32_RESOURCE
/// @brief MM32 Examples resource modules
/// @{

////////////////////////////////////////////////////////////////////////////////
/// @defgroup MM32_Exported_Constants
/// @{

////////////////////////////////////////////////////////////////////////////////
/// @defgroup MM32_Exported_Variables
/// @{
#ifdef _UART_C_
#define GLOBAL

#else
#define GLOBAL extern

#endif

#undef GLOBAL

/// @}

////////////////////////////////////////////////////////////////////////////////
/// @defgroup MM32_Exported_Functions
/// @{
#define RDDATAMAX 240
#define R_STX 0xAA
#define R_STY 0xAB
#define R_EXT 0xA5

//  通信规约 应答指令
#define CMD_00H_SUCCESS (char)0x00        // 指令执行成功
#define CMD_00H_INSTRUCT_FAULT (char)0x01 // 指令执行失败（因未知原因造成的指令不能正常执行）
#define CMD_00H_VERIFY_FAULT (char)0x10   // 接收数据帧校验错误
#define CMD_00H_NO_INSTRUCT (char)0x11    // 不能识别的指令
#define CMD_00H_NO_RUN (char)0x12         // 指令无法执行（因某些条件限制，指令暂不能被执行）

extern char Answerbuf[]; // 应答命令
// 0:成功   1:失败   2:校验错误    3:未能识别   4:无法执行

void Send(u16 x);
uint8_t GetBcc(uint8_t *dat, uint8_t len);
uint8_t GetSum(uint8_t *dat, uint8_t len);
void UART1_Init(uint32_t BaudRate);
uint8_t GetAFrame_From_UARTBuff(uint8_t *buf);
uint8_t GetData_From_UARTBuff(uint8_t *buff, uint8_t no, uint8_t flag);
void UART1_Send_WEDS(void *buf, uint8_t cmd, uint16_t len);
void SendBuf(uint8_t *dat, uint16_t len);

/// @}

/// @}

/// @}

////////////////////////////////////////////////////////////////////////////////
#endif
////////////////////////////////////////////////////////////////////////////////
