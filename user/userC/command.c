#include "command.h"
#include "User_Card.h"
#include "User_FLASH.h"
#include "User_Gpio.h"
#include "User_IAP.h"
#include "User_Timer.h"
#include "User_Uart.h"
#include "cpu_app.h"
#include "cpu_card.h"
#include "delay.h"
#include "fm175xx.h"
#include "include.h"
#include "mifare_card.h"
#include <stdlib.h>
#include <string.h>
#include "type_a.h"
char HTbuf[] = {0x04, 0x01}; // 硬件版本

//// 新版本硬件，按键值改变，按键芯片上电GPIO => PA14 拉低
#if ONLY_CPU
char Ver[] = "04_01_02_01_20250722_CPU_01";
#else
char Ver[] = "04_01_02_01_20250722_01";
#endif

/// Fix：按键#反应慢，刷设置卡1次设置地址2，成功卡不响嘀
// "04_01_01_01_20250717_01";

/// Fix：修改设置卡判断函数，使用卡号判断，只有第一次读取内容
// "04_01_01_01_20250716_01";

/// Fix：IC卡扇区读写错误，原因是设置卡读头扇区内容，后续读取失败
// "04_01_01_01_20250709_01";

/// Fix：刷设置卡设置485地址，不可以重复设置；Fix：按键第二次设置485地址后蜂鸣器长鸣
// "04_01_01_01_20250605_01";

/// 关闭天线定时开关功能，按键扫码20ms,增加去抖5ms第二次，按键灵敏度调整到 0x9B
// "04_01_01_01_20250415_01";

/// 关闭天线定时开关功能，按键扫码20ms,增加去抖5ms第二次
// "04_01_01_01_20250324_01";

/// 按键1-4设置设备地址
// "04_01_01_01_20241202_01";

/// key sensitivity 0x97 -> 0xAC
// "04_01_01_01_20240614_01";

/// 原始版本
// "04_01_01_01_20220831_01";

// CPU 透明传输指令
char CmdPiccDataExchange(unsigned char *ptCmd)
{
	unsigned char Status;
	unsigned char TPDU_Send[30];
	uint8_t len;
	len = ptCmd[2] - 2;
	memcpy(TPDU_Send, &ptCmd[5], len);

	Status = APDU_Transceive(len, TPDU_Send, &ptCmd[2], &ptCmd[5]);

	if (Status != USER_OK)
	{
		return USER_ERROR;
	}
	return USER_OK;
}

char CmdPiccDataExchange_check(unsigned char *ptCmd)
{
	unsigned char Status;
	unsigned char TPDU_Send[30];
	uint8_t len;
	len = ptCmd[2] - 2;
	memcpy(TPDU_Send, &ptCmd[5], len);

	Status = APDU_Transceive(len, TPDU_Send, &ptCmd[2], &ptCmd[5]);

	if (Status != USER_OK)
	{
		return USER_ERROR;
	}
	if ((ptCmd[ptCmd[2] + 3]) != 0x90)
	{
		return USER_ERROR; // 错误
	}
	if ((ptCmd[ptCmd[2] + 4]) != 0x00)
	{
		return USER_ERROR; // 错误
	}
	return USER_OK;
}

void CommandRan(void)
{

	uint8_t len = 0;
	uint8_t buff[200]; // 256
	uint8_t buff1[50];
	
	int err1;

	if ((err1 = LUart0GetWFrame(buff)) == 0)
	{
		return;
	}

	if (err1 < 0)
	{
		UART1_Send_WEDS(&Answerbuf[2], 0, 1);
		return;
	}

	if (buff[1] == R_ADD || buff[1] == 0xff)
	{

		switch (buff[3])
		{
		/*获取版本号*/
		case 0x33:
			if (buff[2] != 0x03)
			{
				UART1_Send_WEDS(&Answerbuf[3], 0, 1);
			}
			else
			{
				UART1_Send_WEDS(Ver, 0x33, strlen(Ver));
			}
			break;

		/*获取从机地址*/
		case 0x34:
			UART1_Send_WEDS(&R_ADD, 0x34, 1);
			break;

		/*设置从机地址*/
		case 0x35:

			if (USER_FLASH_Write(FLASH_PCD_ADDR, buff[5]) == USER_OK)
			{
				R_ADD = buff[5];
				UART1_Send_WEDS(&R_ADD, 0x35, 1);
			}
			else
			{
				UART1_Send_WEDS(&Answerbuf[1], 0, 1);
			}
			break;

		/*清除地址*/
		case 0x36:
			AddWriteFlag = ADDWRITE_START;
			R_ADD = 0xff; // 清除地址
			LED_CLOSE();
			User_FLASH_Erase_u32(FLASH_PCD_ADDR); // 清除地址
			break;

		/*蜂鸣器LED操作*/
		case 0x38:
			//			pcd_RST();
			if (buff[5] == 0x04)
			{
				set_tip_timer(TIPS_MODE_CARD_OK, buff[6] * 10);
				Tips_mode_ok = buff[6] * 100;
			}
			else if (buff[5] == 0x05)
			{
				set_tip_timer(TIPS_MODE_CARD_ERR, TIPS_TIMER_CARD_ERR);
			}
			else if (buff[5] == 0x10)
			{
				KEY_VOICED = TIPS_KEY_NO_VOICED;
			}
			else if (buff[5] == 0x11)
			{
				KEY_VOICED = TIPS_KEY_VOICED;
			}
			break;

		default:
			break;
		}
	}
	if (buff[1] == R_ADD && R_ADD != 0xff) // ----modify by lish
	{

		switch (buff[3])
		{
		/*CPU卡透传*/
		case 0x31:

			err1 = CmdPiccDataExchange(buff);
			if (err1 == USER_OK)
			{

				UART1_Send_WEDS(buff + 5, 0x31, buff[2]);
			}
			else
			{
				UART1_Send_WEDS(&Answerbuf[3], 0, 1);
			}

			Read_Card_Timer = READ_CARD_TIME;
			break;
		/*IAP在线升级*/
		case 0x3A:
			if (buff[2] != 0x03)
			{
				UART1_Send_WEDS(&Answerbuf[3], 0, 1);
			}
			else if (buff[5] == 0x11)
			{
				UART1_Send_WEDS(HTbuf, 0x3A, 2);
				delay_ms(1000); // 延时3s
				Feed_IDOG();
				delay_ms(1000);
				Feed_IDOG();
				delay_ms(1000);
				Feed_IDOG();
				IAP_SoftReset();
			}
			else if (buff[5] == 0x10)
			{
				UART1_Send_WEDS(HTbuf, 0x3A, 2);
			}
			else
			{
				UART1_Send_WEDS(&Answerbuf[3], 0, 1);
			}
			break;

			/*WG读卡模式，只读CPU*/
#if ONLY_CPU
		case 0x44:
			/*设置读卡模式*/
			if (buff[5] < 0xFF)
			{
				if (buff[5] == 0x00) // 读所有卡
				{
					UART1_Send_WEDS(&Answerbuf[1], 0, 1); // 失败
				}
				else if (buff[5] == 0x01) // 只读cpu卡
				{
					WG_OUT_type = buff[5];
					UART1_Send_WEDS(&WG_OUT_type, 0x44, 1);
				}
				else // 错误
				{
					UART1_Send_WEDS(&Answerbuf[3], 0, 1); // 不能识别
				}
			}
			else
			{
				WG_OUT_type = USER_FLASH_Read(FLASH_WG_TYPE);
				UART1_Send_WEDS(&WG_OUT_type, 0x44, 1);
			}
			break;
#else
		case 0x44:
			/*设置读卡模式*/
//			if (buff[5] < 0xFF)
//			{
//				WG_OUT_type = buff[5];
//				if (USER_FLASH_Write(FLASH_WG_TYPE, WG_OUT_type) == USER_OK)
//				{
//					UART1_Send_WEDS(&WG_OUT_type, 0x44, 1);
//				}
//			}
//			else
//			{
//				WG_OUT_type = USER_FLASH_Read(FLASH_WG_TYPE);
//				UART1_Send_WEDS(&WG_OUT_type, 0x44, 1);
//			}
			break;
#endif
		/*主动寻卡*/
		case 0x61:
			if (buff[5] == 0x94) // 读IC卡和复合卡
			{
                // if (WG_OUT_type != WG_OUT_CPU) // 如果读头没有配置只读
                if (1)
				{
					err1 = TypeA_CardActive(picc_atqa, picc_uid, picc_sak);

					if (err1 == USER_OK)
					{
						buff1[0] = 0x94;

						if (err1 == USER_OK)
						{
                            User_Card_Uid();
                            memcpy(buff1 + 1, USER_CARD.UID.Uid, USER_CARD.UID.len);
                            UART1_Send_WEDS(buff1, 0x61, USER_CARD.UID.len + 1);
						}
						else
						{
							if (len == 0)
							{
								UART1_Send_WEDS(&Answerbuf[1], 0, 1);
							}
						}
					}
					else
					{
						if (Off_Rf_Delay == 0)
						{
							// Set_Rf(0); // 10分钟未寻到卡，寻卡后关天线
						}
						if (len == 0)
						{
							UART1_Send_WEDS(&Answerbuf[1], 0, 1);
						}
					}
				}
				else
				{
					UART1_Send_WEDS(&Answerbuf[1], 0, 1);
				}

				Read_Card_Timer = READ_CARD_TIME;
				break;
			}

			else if (buff[5] == 0x95) // 只读CPU卡
			{
				err1 = TypeA_CardActive(picc_atqa, picc_uid, picc_sak);

				if (err1 == USER_OK)
				{
					//	buff1[0] = 0x94;

					if (CPU_CARD_Rats(0x02, 0x80, &len, buff1) == USER_OK) // CPU卡片RATS操作
					{
						buff1[0] = 0x95;
					}
					else
					{
						//	buff1[0] = 0x94;
						//	err1 = TypeA_CardActive(picc_atqa,picc_uid,picc_sak);
						UART1_Send_WEDS(&Answerbuf[1], 0, 1); // 执行失败
					}
					if (err1 == USER_OK)
					{
						User_Card_Uid();
						memcpy(buff1 + 1, USER_CARD.UID.Uid, USER_CARD.UID.len);
						UART1_Send_WEDS(buff1, 0x61, USER_CARD.UID.len + 1);
					}
					else
					{
						if (len == 0)
						{
							UART1_Send_WEDS(&Answerbuf[1], 0, 1);
						}
					}
				}
				else
				{
					if (Off_Rf_Delay == 0)
					{
						// Set_Rf(0); // 10分钟未寻到卡，寻卡后关天线
					}
					if (len == 0)
					{
						UART1_Send_WEDS(&Answerbuf[1], 0, 1);
					}
				}
				Read_Card_Timer = READ_CARD_TIME;
				break;
			}
			else if (buff[5] == 0x9A) // 读S70卡暂未添加
			{
				//
				UART1_Send_WEDS(&Answerbuf[4], 0, 1); // 无法执行的指令
				break;
			}
			else
			{
				UART1_Send_WEDS(&Answerbuf[3], 0, 1); // 不能识别的指令
				break;
			}

		/*寻CPU卡复位应答*/
		case 0x62:
			err1 = TypeA_CardActive(picc_atqa, picc_uid, picc_sak);
			if (err1 == USER_OK)
			{
				if (CPU_CARD_Rats(0x02, 0x80, &len, buff) == USER_OK) // CPU卡片RATS操作
				{
					User_Card_Uid();
					buff1[0] = USER_CARD.UID.len;
					memcpy(buff1 + 1, USER_CARD.UID.Uid, USER_CARD.UID.len);

					buff1[USER_CARD.UID.len + 1] = len;
					memcpy(buff1 + USER_CARD.UID.len + 2, buff, len);
					USER_CARD.UID.len += (2 + len);
					UART1_Send_WEDS(buff1, 0x62, USER_CARD.UID.len);
				}
				else
				{
					if (len == 0)
					{
						UART1_Send_WEDS(&Answerbuf[1], 0, 1);
					}
				}
			}
			else
			{
				if (Off_Rf_Delay == 0)
				{
					// Set_Rf(0); // 10分钟未寻到卡，寻卡后关天线
				}
				if (len == 0)
				{
					UART1_Send_WEDS(&Answerbuf[1], 0, 1);
				}
			}
			Read_Card_Timer = READ_CARD_TIME;
			break;

		/*带秘钥读块数据*/
		case 0x80:
			/*四字节卡*/

			if (buff[2] == 0x0F)
			{
				uid_exchange(buff + 5, 4); // 把上位机发下来的卡号再逆序回去
				if ((err1 = Mifare_Auth(buff[11], buff[9], buff + 12, buff + 5)) == USER_OK)
				{
					if ((err1 = Mifare_Blockread(buff[9] * 4 + buff[10], buff1)) == USER_OK)
					{
						UART1_Send_WEDS(buff1, 0x80, 16);
					}
				}
			}
			/*七字节卡*/
			if (buff[2] == 0x12)
			{
				uid_exchange(buff + 5, 7); // 把上位机发下来的卡号再逆序回去
				if ((err1 = Mifare_Auth(buff[14], buff[12], buff + 15, buff + 5)) == USER_OK)
				{
					if ((err1 = Mifare_Blockread(buff[12] * 4 + buff[13], buff1)) == USER_OK)
					{
						UART1_Send_WEDS(buff1, 0x80, 16);
					}
				}
			}
			/*未能识别指令*/
			if (buff[2] != 0x0F && buff[2] != 0x12)
			{
				UART1_Send_WEDS(&Answerbuf[3], 0, 1);
			}
			/*执行失败*/
			else if (err1 != USER_OK)
			{
				UART1_Send_WEDS(&Answerbuf[1], 0, 1);
			}
			Read_Card_Timer = READ_CARD_TIME;
			break;

		/*不带秘钥读块数据*/
		case 0x82:
			/*四字节卡*/
			if (buff[2] == 0x08)
			{
				if ((err1 = Mifare_Blockread(buff[9] * 4 + buff[10], buff1)) == USER_OK)
				{
					UART1_Send_WEDS(buff1, 0x82, 16);
				}
			}
			/*7字节卡号*/
			else if (buff[2] == 0x0B)
			{
				if ((err1 = Mifare_Blockread(buff[12] * 4 + buff[13], buff1)) == USER_OK)
				{
					UART1_Send_WEDS(buff1, 0x82, 16);
				}
			}
			/*未能识别指令*/
			if (buff[2] != 0x08 && buff[2] != 0x0B)
			{
				UART1_Send_WEDS(&Answerbuf[3], 0, 1);
			}
			/*执行失败*/
			else if (err1 != USER_OK)
			{
				UART1_Send_WEDS(&Answerbuf[1], 0, 1);
			}
			Read_Card_Timer = READ_CARD_TIME;
			break;

		/*带秘钥写块数据*/
		case 0x81:
			/*四字节卡号*/
			if (buff[2] == 0x1F)
			{
				uid_exchange(buff + 5, 4); // 把上位机发下来的卡号再逆序回去
				if ((err1 = Mifare_Auth(buff[11], buff[9], buff + 12, buff + 5)) == USER_OK)
				{
					err1 = Mifare_Blockwrite(buff[9] * 4 + buff[10], buff + 18);
				}
			}
			/*7字节卡号*/
			else if (buff[2] == 0x22)
			{
				uid_exchange(buff + 5, 7); // 把上位机发下来的卡号再逆序回去
				if ((err1 = Mifare_Auth(buff[14], buff[12], buff + 15, buff + 5)) == USER_OK)
				{
					err1 = Mifare_Blockwrite(buff[12] * 4 + buff[13], buff1 + 21);
				}
			}
			/*未能识别指令*/
			if (buff[2] != 0x1F && buff[2] != 0x22)
			{
				UART1_Send_WEDS(&Answerbuf[3], 0, 1);
			}
			/*执行成功*/
			else if (err1 == USER_OK)
			{
				UART1_Send_WEDS(&Answerbuf[0], 0, 1);
			}
			/*执行失败*/
			else if (err1 != USER_OK)
			{
				UART1_Send_WEDS(&Answerbuf[1], 0, 1);
			}
			Read_Card_Timer = READ_CARD_TIME;
			break;

		/*不带秘钥写块数据*/
		case 0x83:
			/*四字节卡号*/
			if (buff[2] == 0x18)
			{
				err1 = Mifare_Blockwrite(buff[9] * 4 + buff[10], buff + 11);
			}
			/*七字节卡号*/
			else if (buff[2] == 0x1B)
			{
				err1 = Mifare_Blockwrite(buff[9] * 4 + buff[10], buff + 14);
			}

			/*未能识别指令*/
			if (buff[2] != 0x18 && buff[2] != 0x1B)
			{
				UART1_Send_WEDS(&Answerbuf[3], 0, 1);
			}
			/*执行成功*/
			else if (err1 == USER_OK)
			{
				UART1_Send_WEDS(&Answerbuf[0], 0, 1);
			}
			/*执行失败*/
			else if (err1 != USER_OK)
			{
				UART1_Send_WEDS(&Answerbuf[1], 0, 1);
			}
			Read_Card_Timer = READ_CARD_TIME;
			break;

		default:
			break;
		}
	}
}
/*****************************************************************************************
**  函数名称：	HEX_TO_ASCII
**  函数作用：	16进制转换ASCII
**  入口参数：	data1：HEX数据首地址
**						data2：存放ASCII数据首地址
**						len：	 HEX数据长度（byte）最大4
**  返回值：		转换后数据长度
******************************************************************************************/
uint8_t HEX_TO_ASCII(uint8_t *data1, uint8_t *data2, uint8_t len)
{

	uint32_t buff[] = {1000000000, 100000000, 10000000, 1000000, 100000, 10000, 1000, 100, 10, 1};
	uint32_t data = 0;
	uint32_t j;
	uint8_t i, z, k;
	if (len >= 4)
		len = 4;
	for (i = 0; i < len; i++)
	{
		data = data << 8;
		data |= data1[i];
	}
	for (z = 0; z < 10; z++)
	{
		if (data >= buff[z])
			i = z + 1;
	}
	for (z = 0; z < i; z++)
	{
		j = 1;
		for (k = 0; k < abs(z - (i - 1)); k++)
		{
			j *= 10;
		}
		data2[z] = (data / j % 10) + '0';
	}
	return i;
}
