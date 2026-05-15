#include "main.h"

#define APDU_Debug 0

unsigned char CPU_Send_Buff[255], CPU_Rece_Buff[255], CPU_Send_Len, CPU_Rece_Len;

unsigned char APDU_Transceive(unsigned char send_len, unsigned char *send_buff, unsigned char *rece_len, unsigned char *rece_buff)
{
	unsigned char i, result, tpdu_rx_len;
	unsigned char wtx_count = 0;
	*rece_len = 0;

#if APDU_Debug
	SendBuf((uint8_t*)"<- CPU_CARD.PCB = ", 19);
	SendBuf(&CPU_CARD_data.PCB, 1);
	SendBuf((uint8_t*)"\r\n", 2);
	SendBuf((uint8_t*)"<- CPU_CARD.CID = ", 19);
	SendBuf(&CPU_CARD_data.CID, 1);
	SendBuf((uint8_t*)"\r\n", 2);
	SendBuf((uint8_t*)"<- CPU_CARD.FSD = ", 19);
	SendBuf(&CPU_CARD_data.FSD, 1);
	SendBuf((uint8_t*)"\r\n", 2);
#endif


	if (send_len > CPU_CARD_data.FSD) // 发送长度不能超过卡片ATS中定义的最大接收帧长度
	{
		return USER_ERROR;
	}

	result = CPU_CARD_I_Block(send_len, send_buff, &(*rece_len), rece_buff);

	if (result == USER_OK)
	{
		while (1)
		{
			Feed_IDOG(); // APDU 循环中喂狗, 防止身份证WTX多次延时导致看门狗复位

			if ((CPU_CARD_data.PCB & 0xF0) == 0xF0) // WTX
			{
				wtx_count++;
				if (wtx_count > 10) return ERROR; // WTX 次数限制, 防止死循环
				result = CPU_CARD_WTX(CPU_CARD_data.WTXM, &tpdu_rx_len, rece_buff);
				if (result != USER_OK)
					return ERROR;
				CPU_CARD_data.PCB = *rece_buff;
				if ((CPU_CARD_data.PCB & 0xF0) == 0xF0) // WTX
				{
					if (CPU_CARD_data.PCB & 0x08)
						CPU_CARD_data.WTXM = *(rece_buff + 2);
					else
						CPU_CARD_data.WTXM = *(rece_buff + 1);
				}
				*rece_len = tpdu_rx_len;
			}

			if ((CPU_CARD_data.PCB & 0xF0) == 0x10) // R_Block
			{
				CPU_CARD_PCB_CONVER();
				result = CPU_CARD_R_Block(&tpdu_rx_len, rece_buff + (*rece_len));
				if (result != USER_OK)
					return ERROR;
				CPU_CARD_data.PCB = *(rece_buff + (*rece_len));
				if (CPU_CARD_data.PCB & 0x08)
				{
					for (i = 0; i < tpdu_rx_len - 2; i++)
						*(rece_buff + i + (*rece_len)) = *(rece_buff + i + (*rece_len) + 2);
					*rece_len = *rece_len + tpdu_rx_len - 2;
				}
				else
				{
					for (i = 0; i < tpdu_rx_len - 1; i++)
						*(rece_buff + i + (*rece_len)) = *(rece_buff + i + (*rece_len) + 1);
					*rece_len = *rece_len + tpdu_rx_len - 1;
				}
			}

			if ((CPU_CARD_data.PCB & 0xF0) == 0x00) // I_Block
			{
				if (result == USER_OK)
				{
					CPU_CARD_PCB_CONVER();
					if (CPU_CARD_data.PCB & 0x08) // cid存在
					{
						*rece_len = *rece_len - 2;
						memmove(rece_buff, rece_buff + 2, *rece_len);
					}
					else
					{
						*rece_len = *rece_len - 1;
						memmove(rece_buff, rece_buff + 1, *rece_len);
					}
					return USER_OK;
				}
				else
					return ERROR;
			}

			/* PCB 不匹配任何已知块类型, 防止死循环 */
			if ((CPU_CARD_data.PCB & 0xF0) != 0x00 &&
				(CPU_CARD_data.PCB & 0xF0) != 0x10 &&
				(CPU_CARD_data.PCB & 0xF0) != 0xF0)
			{
				return ERROR;
			}
		}
	}
	return ERROR;
}

unsigned char CPU_APP(void)
{
	unsigned char result;
	// HZ5xx_PCD_Read_TypeA_Card_Activate(CARD_ATQA,CARD_UID,CARD_SAK);
	result = CPU_CARD_Rats(0x02, 0x80, &CPU_Rece_Len, CPU_Rece_Buff); // CPU卡片RATS操作
	if (result != USER_OK)
	{
		//		Uart_Send_Msg("-> Card RATS ERROR\r\n");
		return ERROR;
	}
	else {
		SendBuf(CPU_Rece_Buff, CPU_Rece_Len);
	}

	//	Uart_Send_Msg("-> Card RATS USER_OK\r\n");
	//	Uart_Send_Msg("<- Ats = ");Uart_Send_Hex(CPU_Rece_Buff,CPU_Rece_Len);Uart_Send_Msg("\r\n");
	/*
		CPU_Send_Len=7;
		memcpy(CPU_Send_Buff,"\x00\xA4\x00\x00\x02\x3F\x00",CPU_Send_Len);//选择MF文件
		result = APDU_Transceive(CPU_Send_Len,CPU_Send_Buff,&CPU_Rece_Len,CPU_Rece_Buff);
		if(result==USER_OK)
		   {
				  UART1_Send_Buf(CPU_Rece_Buff,CPU_Rece_Len);
		 }
		if(result !=USER_OK)
			{
	//		Uart_Send_Msg("-> Select MF ERROR\r\n");
			return ERROR;
			}
			*/
	//	Uart_Send_Msg("-> Select MF USER_OK\r\n");
	//	Uart_Send_Msg("<- Return = ");Uart_Send_Hex(CPU_Rece_Buff,CPU_Rece_Len);Uart_Send_Msg("\r\n");

	/*
CPU_Send_Len=20;
memcpy(CPU_Send_Buff,"\x00\xA4\x04\x00\x0E\x32\x50\x41\x59\x2E\x53\x59\x53\x2E\x44\x44\x46\x30\x31\x00",CPU_Send_Len);//选择MF文件
result = APDU_Transceive(CPU_Send_Len,CPU_Send_Buff,&CPU_Rece_Len,CPU_Rece_Buff);
		if(result==USER_OK)
   {
		  UART1_Send_Buf(CPU_Rece_Buff,CPU_Rece_Len);
 }
if(result !=USER_OK)
	{
//		Uart_Send_Msg("-> Select File 1 ERROR\r\n");
	return ERROR;
	}
//	Uart_Send_Msg("-> Select File 1 USER_OK\r\n");
//	Uart_Send_Msg("<- Return = ");Uart_Send_Hex(CPU_Rece_Buff,CPU_Rece_Len);Uart_Send_Msg("\r\n");

CPU_Send_Len=14;
memcpy(CPU_Send_Buff,"\x00\xA4\x04\x00\x08\xA0\x00\x00\x03\x33\x01\x01\x01\x00",CPU_Send_Len);//选择MF文件
result = APDU_Transceive(CPU_Send_Len,CPU_Send_Buff,&CPU_Rece_Len,CPU_Rece_Buff);
		if(result==USER_OK)
   {
		  UART1_Send_Buf(CPU_Rece_Buff,CPU_Rece_Len);
 }
if(result !=USER_OK)
	{
//		Uart_Send_Msg("-> Select File 2 ERROR\r\n");
	return ERROR;
	}
//	Uart_Send_Msg("-> Select File 2 USER_OK\r\n");
//	Uart_Send_Msg("<- Return = ");Uart_Send_Hex(CPU_Rece_Buff,CPU_Rece_Len);Uart_Send_Msg("\r\n");

result = CPU_CARD_Deselect();
if(result !=USER_OK)
	{
//		Uart_Send_Msg("-> Deselect ERROR\r\n");
	return ERROR;
	}
//	Uart_Send_Msg("-> Deselect USER_OK\r\n");
*/
	return USER_OK;
}
