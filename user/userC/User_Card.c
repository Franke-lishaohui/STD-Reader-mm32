#include "user_card.h"
#include "type_a.h"

TYPEA_CARD USER_CARD;

void uid_exchange(uint8_t *dat, uint8_t len)
{
	uint8_t i, k;
	for (i = 0; i < len / 2; i++)
	{
		k = dat[i];
		dat[i] = dat[len - i - 1];
		dat[len - i - 1] = k;
	}
}

/*****************************************************************************************
**  函数名称：User_Card_Uid
**  函数作用：将获取的UID卡号重新排序
**  入口参数：
**  返回值：
******************************************************************************************/
void User_Card_Uid(void)
{
	if ((picc_atqa[0] & 0xC0) == 0x00) // M1卡,ID号只有4位
	{
		USER_CARD.UID.len = 4;
		USER_CARD.UID.Uid[0] = picc_uid[3];
		USER_CARD.UID.Uid[1] = picc_uid[2];
		USER_CARD.UID.Uid[2] = picc_uid[1];
		USER_CARD.UID.Uid[3] = picc_uid[0];
	}
	if ((picc_atqa[0] & 0xC0) == 0x40) // ID号有7位
	{
		USER_CARD.UID.len = 7;
		USER_CARD.UID.Uid[0] = picc_uid[8];
		USER_CARD.UID.Uid[1] = picc_uid[7];
		USER_CARD.UID.Uid[2] = picc_uid[6];
		USER_CARD.UID.Uid[3] = picc_uid[5];
		USER_CARD.UID.Uid[4] = picc_uid[3];
		USER_CARD.UID.Uid[5] = picc_uid[2];
		USER_CARD.UID.Uid[6] = picc_uid[1];
	}
	if ((picc_atqa[0] & 0xC0) == 0x80) // ID号有10位
	{
	}
}
