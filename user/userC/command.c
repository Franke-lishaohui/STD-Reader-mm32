#include "include.h"
char HTbuf[] = {0x04, 0x01}; // 硬件版本

//// 新版本硬件，按键值改变，按键芯片上电GPIO => PA14 拉低
#if ONLY_CPU
char Ver[] = "2G-Reader-MM32-2025082608-CPU";
#else
char Ver[] = "2G-Reader-MM32-20250090311-STD";
#endif

/**
 * @brief 清理IRQ FIFO相关状态和缓冲区
 * 
 * 该函数用于清理中断请求和FIFO缓冲区的相关状态，
 * 包括清除FIFO缓冲区、清除中断标志等操作。
 * 
 * @param 无
 * 
 * @return 无
 * 
 * @note 该函数按顺序执行以下操作：
 *       1. 清除FIFO缓冲区
 *       2. 清除中断标志寄存器
 */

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

	uint8_t err1 = 0;

	if ((err1 = GetAFrame_From_UARTBuff(buff)) == 0)
	{
		return;
	}

	if (err1 == CMD_00H_VERIFY_FAULT)
	{
		UART1_Send_WEDS(&Answerbuf[2], 0, 1);
		return;
	}

	switch (buff[3])
	{
	/*CPU卡透传*/
	case 0x31:
		if (g_CPU_card_rats == 0 || g_card_leaved == 1) // CPU卡未复位
		{
			UART1_Send_WEDS(&Answerbuf[2], 0, 1);
			return;
		}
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
	/* PSAM卡透传 */
	case 0x32:
		err1 = PSAMDataExchangeCheck(buff);
        
		if (err1 == USER_OK)
		{
			UART1_Send_WEDS(buff + 5, 0x32, buff[2]);
		}
		else
		{
			UART1_Send_WEDS(&Answerbuf[3], 0, 1);
		}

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

	/*设置读卡模式*/
	case 0x44:
		if (buff[5] < 0xFF)
		{
			G_Reader_Mode = buff[5];
			if (USER_FLASH_Write(FLASH_READER_MODE, G_Reader_Mode) == USER_OK)
			{
				UART1_Send_WEDS(&G_Reader_Mode, 0x44, 1);
			}
		}
		else
		{
			G_Reader_Mode = USER_FLASH_Read(FLASH_READER_MODE);
			UART1_Send_WEDS(&G_Reader_Mode, 0x44, 1);
		}
		break;
	/*主动寻卡*/
	case 0x61:
		if (buff[5] == 0x94) // 读IC卡和复合卡
		{
			err1 = TypeA_CardActive(picc_atqa, picc_uid, picc_sak, 0x01);

			if (err1 == USER_OK)
			{
				buff1[0] = 0x94;
				User_Card_Uid();

				if (err1 == USER_OK)
				{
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
				if (len == 0)
				{
					UART1_Send_WEDS(&Answerbuf[1], 0, 1);
				}
			}
			Read_Card_Timer = READ_CARD_TIME;
			break;
		}
		else if (buff[5] == 0x95) // 只读CPU卡
		{
			err1 = TypeA_CardActive(picc_atqa, picc_uid, picc_sak, 0x01);
			if (err1 == USER_OK)
			{
				User_Card_Uid();
				err1 = CPU_CARD_Rats(0x02, 0x80, &len, buff1);

				if (err1 == USER_OK) // CPU卡片RATS操作
				{
					g_CPU_card_rats = 1;
					buff1[0] = 0x95;
					memcpy(buff1 + 1, USER_CARD.UID.Uid, USER_CARD.UID.len);
					UART1_Send_WEDS(buff1, 0x61, USER_CARD.UID.len + 1);
				}
				else
				{
					g_CPU_card_rats = 0;
					if (len == 0)
					{
						UART1_Send_WEDS(&Answerbuf[1], 0, 1); // 执行失败
					}
				}
			}
			else
			{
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
		err1 = TypeA_CardActive(picc_atqa, picc_uid, picc_sak, 0x01);
		if (err1 == USER_OK)
		{
			if (CPU_CARD_Rats(0x02, 0x80, &len, buff) == USER_OK) // CPU卡片RATS操作
			{
				g_CPU_card_rats = 1;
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
				g_CPU_card_rats = 0;
				if (len == 0)
				{
					UART1_Send_WEDS(&Answerbuf[1], 0, 1);
				}
			}
		}
		else
		{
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
		if (g_card_leaved) // 卡片离开
		{
			UART1_Send_WEDS(&Answerbuf[2], 0, 1);
			return;
		}
		Read_Card_Timer = READ_CARD_TIME;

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
		break;

	/*不带秘钥读块数据*/
	case 0x82:
		/*四字节卡*/
		if (g_card_leaved) // 卡片离开
		{
			UART1_Send_WEDS(&Answerbuf[2], 0, 1);
			return;
		}
		Read_Card_Timer = READ_CARD_TIME;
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
		break;

	/*带秘钥写块数据*/
	case 0x81:
		/*四字节卡号*/
		if (g_card_leaved) // 卡片离开
		{
			UART1_Send_WEDS(&Answerbuf[2], 0, 1);
			return;
		}
		Read_Card_Timer = READ_CARD_TIME;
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
		break;

	/*不带秘钥写块数据*/
	case 0x83:
		/*四字节卡号*/
		if (g_card_leaved) // 卡片离开
		{
			UART1_Send_WEDS(&Answerbuf[2], 0, 1);
			return;
		}
		Read_Card_Timer = READ_CARD_TIME;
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
		break;

	default:
		break;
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
