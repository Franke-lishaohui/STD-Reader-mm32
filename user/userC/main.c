#include "User_Card.h"
#include "User_FLASH.h"
#include "User_Gpio.h"
#include "User_Spi.h"
#include "User_Timer.h"
#include "User_Uart.h"
#include "command.h"
#include "cpu_card.h"
#include "delay.h"
#include "fm175xx.h"
#include "include.h"
#include "mifare_card.h"
#include "type_a.h"
#include <string.h>

uint8_t t__addr = 0;
// 张晖定制
// #define MAX_DOOR_NOMBER 40

/*

Use MicroLIB   不要打√

*/

uint8_t g_star_count = 0;	  // pushdown '*' counter
uint8_t g_setaddr_mode = 0;	  // 1=set addr mode 0=normal
uint8_t g_addr_tmp = 0xff;	  // addr value
uint8_t g_setaddr_locked = 0; // 新增：防止#后立即进入设置模式

// 小端模式：uint8_t[4] 转 uint32_t
uint32_t bytes_to_uint32_le(const uint8_t aa[4])
{
	return ((uint32_t)aa[0]) |
		   ((uint32_t)aa[1] << 8) |
		   ((uint32_t)aa[2] << 16) |
		   ((uint32_t)aa[3] << 24);
}

// 逆函数：uint32_t 转小端模式 uint8_t[4]
void uint32_to_bytes_le(uint32_t val, uint8_t aa[4])
{
	aa[0] = (uint8_t)(val & 0xFF);
	aa[1] = (uint8_t)((val >> 8) & 0xFF);
	aa[2] = (uint8_t)((val >> 16) & 0xFF);
	aa[3] = (uint8_t)((val >> 24) & 0xFF);
}
// 设置设备的485地址
// a_addr : address value [1, 4]
void f_set_addr(uint8_t a_addr)
{
	LED_CLOSE();
	User_FLASH_Erase_u32(FLASH_PCD_ADDR); // 清除地址
	// 张晖定制
	// if (1 <= a_addr && a_addr <= 40)
	R_ADD = a_addr;
	if (USER_FLASH_Write(FLASH_PCD_ADDR, a_addr) == USER_OK)
	{
		set_tip_timer(TIPS_MODE_YOWL, TIPS_MODE_TIMER_OK);
		LED_BLUE();
	}
	else
	{
		set_tip_timer(TIPS_MODE_CARD_ERR, TIPS_TIMER_CARD_ERR);
	}
	if (a_addr == 0xff)
	{
		User_FLASH_Erase_u32(FLASH_SET_CARD_NO);			// 清除地址
		memset(G_set_card_no, 0xFF, sizeof(G_set_card_no)); // 清除设置卡号
	}
	t__addr = 0;
	AddWriteFlag = ADDWRITE_NULL;
}

// 检测卡片是否设置卡
// card_number: 卡号
uint8_t is_set_card(uint8_t *card_number)
{
	uint8_t read_ret = 1;
	uint8_t buff[18] = {0};
	uint8_t m_secret[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
	uint32_t t_setting_cardno = 0xffffffff; // 设置卡号

	if ((G_set_card_no[0] == 0xFF) && (G_set_card_no[1] == 0xFF) &&
		(G_set_card_no[2] == 0xFF) && (G_set_card_no[3] == 0xFF))
	{
		// 卡片认证 A秘钥 15扇区
		if (Mifare_Auth(0x01, 0x0f, m_secret, card_number) == 0)
		{

			// 读60块数据，即0x0F扇区 0x00块
			read_ret = Mifare_Blockread(0x3C, buff);
			if (read_ret == USER_OK)
			{
				if (strncmp((const char *)buff, "weds_set_card", 0x0d) == 0)
				{
					memcpy(G_set_card_no, card_number, 4);
					// 设置卡号
					t_setting_cardno = bytes_to_uint32_le(G_set_card_no);
					USER_FLASH_Write(FLASH_SET_CARD_NO, t_setting_cardno);
					TypeA_CardActive(picc_atqa, picc_uid, picc_sak);
					Read_Card_Timer = 2000;
					return (1);
				}
			}
		}
		TypeA_CardActive(picc_atqa, picc_uid, picc_sak);
	}
	else
	{
		// 检测卡号是否设置
		if (strncmp((const char *)card_number, (const char *)G_set_card_no, 4) == 0)
		{
			return (1);
		}
	}

	return (0);
}

/*  电信超级SIM卡（CPU）测试
000001| -> Reset SmartCard
 101ms| <- 3B8880011000000100817100E8
000002| -> 00A4 0400 10 A0000006320101053000300101423050
  14ms| <- 6F0A8408A0000006320101059000
000003| -> 0084 0000 08
  10ms| <- CD8A42BF816D7CF19000
*/
int read_CT_SIM_cpu_card(void)
{
	uint8_t statues = 0;
	// 获取CPU卡随机数
	const uint8_t apdu_random[13] = {0xAA, 0x01, 0x07, 0x31, 0x01, 0x00, 0x84, 0x00, 0x00, 0x04, 0xB6, 0xC2, 0xA5};
	uint8_t apdu_select_app[29] = {
		0xAA, 0x01, 0x17, 0x31, 0x01, 0x00, 0xA4, 0x04, 0x00, 0x10,
		0xA0, 0x00, 0x00, 0x06, 0x32, 0x01, 0x01, 0x05, 0x30, 0x00,
		0x30, 0x01, 0x01, 0x42, 0x30, 0x50, 0x25, 0x05, 0xA5};
	uint8_t buff1[30];
	uint8_t len;

	statues = TypeA_CardActive(picc_atqa, picc_uid, picc_sak);
	if (statues == USER_OK)
	{
		User_Card_Uid();
		if (CPU_CARD_Rats(0x02, 0x80, &len, buff1) == USER_OK)
		{
			memset(buff1, 0, sizeof(buff1)); // 清空buff1
			// 发送APDU命令选择应用
			memcpy(buff1, apdu_select_app, sizeof(apdu_select_app));
			if (CmdPiccDataExchange_check((uint8_t *)buff1) == USER_OK)
			{
				memset(buff1, 0, sizeof(buff1)); // 清空buff1
				// 发送APDU命令获取CPU卡随机数
				memcpy(buff1, apdu_random, sizeof(apdu_random));
				if (CmdPiccDataExchange_check((uint8_t *)buff1) == USER_OK)
				{
					// 发送CPU卡UID
					// memset(buff1, 0, sizeof(buff1));
					// len = HEX_TO_ASCII(USER_CARD.UID.Uid, buff1, USER_CARD.UID.len);
					Send(0x61); // 发送UID命令
					Send(0x62); // 发送UID命令
					Send(0x63); // 发送UID命令
					Send(0x64); // 发送UID命令
					SendBuf(USER_CARD.UID.Uid, USER_CARD.UID.len);
					VerifySucced();
				}
			}
			else
			{
				statues = TypeA_CardActive(picc_atqa, picc_uid, picc_sak);
				statues = USER_ERROR;
			}
		}
		else
		{
			statues = TypeA_CardActive(picc_atqa, picc_uid, picc_sak);
			statues = USER_ERROR;
		}

		TypeA_Halt(); // 修改
	}
	return 0;
}

int main(void)
{
	uint8_t statues = 0;
	// 获取CPU卡随机数
	const uint8_t buff[13] = {0xAA, 0x01, 0x07, 0x31, 0x01, 0x00, 0x84, 0x00, 0x00, 0x04, 0xB6, 0xC2, 0xA5};
	uint8_t buff1[20];
	uint8_t len;

	__enable_irq();
	delay_Init();
	UART1_Init(115200);
	USER_GPIO_Init();

	User_Flash_Function();
	USER_SPI_Init();
	pcd_RST();

	Send(0x11);
	Send(0x22);
	Send(0x33);
	timer14_1ms_init();
	timer3_100us_init();
	Set_Rf(3);
	User_FLASH_Erase_u32(FLASH_APP_UPDATE); // 清除升级标志位

	while (0)
	{
		read_CT_SIM_cpu_card(); // 读取电信SIM卡CPU卡
		CommandRan();
	}
	while (1)
	{
		Feed_IDOG();
		if (!Read_Card_Timer)
		{
			Read_Card_Timer = 200; // 没200ms进行一次寻卡操作
			statues = TypeA_CardActive(picc_atqa, picc_uid, picc_sak);
			if (statues == USER_OK)
			{
				User_Card_Uid();
				// Check  CPU card mode
				if (CPU_CARD_Rats(0x02, 0x80, &len, buff1) == USER_OK)
				{
					memcpy(buff1, buff, sizeof(buff));
					if (CmdPiccDataExchange_check((uint8_t *)buff1) == USER_OK)
					{
						VerifySucced();
					}
					else
					{
						statues = TypeA_CardActive(picc_atqa, picc_uid, picc_sak);
						statues = USER_ERROR;
					}
				}
				else
				{
					statues = TypeA_CardActive(picc_atqa, picc_uid, picc_sak);
					statues = USER_ERROR;
				}

				/*直接发送数据*/
				if (statues == USER_OK)
				{
					len = HEX_TO_ASCII(USER_CARD.UID.Uid, buff1, USER_CARD.UID.len);
					SendBuf(buff1, len);
				}
				TypeA_Halt(); // 修改
			}
			else if (Off_Rf_Delay == 0)
			{
				// Set_Rf(0); // 10分钟未寻到卡，寻卡后关天线
			}
		}

		CommandRan();
	}
}
