#ifndef __COMMAND_H
#define __COMMAND_H
#include "include.h"
#define MAX_DOOR_NOMBER 4
extern uint8_t t__addr;
extern uint8_t HEX_TO_ASCII(uint8_t *data1,uint8_t *data2,uint8_t len);
extern char  CmdPiccDataExchange(unsigned char *ptCmd);
extern void CommandRan(void);
extern char  CmdPiccDataExchange_check(unsigned char *ptCmd);
extern uint8_t is_set_card(uint8_t * card_number);
#endif


