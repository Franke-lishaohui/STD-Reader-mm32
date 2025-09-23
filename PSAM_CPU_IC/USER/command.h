#ifndef __COMMAND_H
#define __COMMAND_H
#include "string.h"
#include "stdint.h"

#define USER_OK 0
#define USER_ERROR 1

extern uint8_t g_CPU_card_rats; // CPU卡RATS标志
extern uint8_t HEX_TO_ASCII(uint8_t *data1, uint8_t *data2, uint8_t len);
extern char CmdPiccDataExchange(unsigned char *ptCmd);
extern void Deal_Comm_cmd(void);
extern char CmdPiccDataExchange_check(unsigned char *ptCmd);
#endif
