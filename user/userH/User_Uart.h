#ifndef __USER_UART_H
#define __USER_UART_H
#include "include.h"

#define RDDATAMAX 240
#define R_STX 0xAA
#define R_STY 0xAB
extern uint8_t R_ADD;
#define R_EXT 0xA5

#define RCC_RS485_EN RCC_AHBENR_GPIOA
#define GPIO_RS485_EN GPIOA
#define Pin_RS485_EN GPIO_Pin_1
#define RS485_TX() GPIO_SetBits(GPIO_RS485_EN, Pin_RS485_EN)
#define RS485_RX() GPIO_ResetBits(GPIO_RS485_EN, Pin_RS485_EN)

//  通信规约 应答指令
#define CMD_00H_SUCCESS (char)0x00        // 指令执行成功
#define CMD_00H_INSTRUCT_FAULT (char)0x01 // 指令执行失败（因未知原因造成的指令不能正常执行）
#define CMD_00H_VERIFY_FAULT (char)0x10   // 接收数据帧校验错误
#define CMD_00H_NO_INSTRUCT (char)0x11    // 不能识别的指令
#define CMD_00H_NO_RUN (char)0x12         // 指令无法执行（因某些条件限制，指令暂不能被执行）

extern char Answerbuf[]; // 应答命令
// 0:成功   1:失败   2:校验错误    3:未能识别   4:无法执行

extern uint8_t GetBcc(uint8_t *dat, uint8_t len);
extern uint8_t GetSum(uint8_t *dat, uint8_t len);
extern void UART1_Init(uint32_t BaudRate);
extern int LUart0GetWFrame(uint8_t *buf);
extern uint8_t LUart0ReceiveBuff(uint8_t *buff, uint8_t no, uint8_t flag);
extern void UART1_Send_WEDS(void *buf, uint8_t cmd, uint16_t len);

#define Send(x)              \
    RS485_TX();              \
    UART_SendData(UART1, x); \
    RS485_RX();
extern void SendBuf(uint8_t *dat, uint16_t len);
extern void NO_ADD_Send_Key(uint8_t *dat, uint8_t len);

#endif
