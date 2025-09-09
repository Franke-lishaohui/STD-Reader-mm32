#ifndef __USER_CARD_H
#define __USER_CARD_H
#include "include.h"

typedef struct
{
	struct
	{
		uint8_t len;
		uint8_t Uid[10];
	} UID;
} TYPEA_CARD;

extern TYPEA_CARD USER_CARD;
extern void uid_exchange(uint8_t *dat, uint8_t len);
void User_Card_Uid(void);
#endif
