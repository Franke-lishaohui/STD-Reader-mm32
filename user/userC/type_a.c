/*************************************************************/
// 2014.03.06修改版
/*************************************************************/
#include "type_a.h"
#include "User_Timer.h"
#include "User_Uart.h"
#include "delay.h"
#include "fm175xx.h"
#include <string.h>

unsigned char picc_atqa[2], picc_uid[15], picc_sak[3];
// ATQA是只有两个字节，UID却是4个字节加一个BCC校验值所以针对7字节UID防碰撞时就需要最多15字节的UID来存放
// SAK是一个字节的SAK+CRC_A(2字节)
/****************************************************************************************/
/*名称：TypeA_Request																	*/
/*功能：TypeA_Request卡片寻卡															*/
/*输入：																				*/
/*       			    			     												*/
/*	       								 												*/
/*输出：																			 	*/
/*	       	pTagType[0],pTagType[1] =ATQA                                         		*/
/*       	USER_OK: 应答正确                                                              	*/
/*	 		USER_ERROR: 应答错误																*/
/****************************************************************************************/
unsigned char TypeA_Request(unsigned char *pTagType)
{
	unsigned char result, send_buff[1], rece_buff[2];
	unsigned int rece_bitlen;
	Clear_BitMask(TxModeReg, 0x80); // 关闭TX CRC
	Clear_BitMask(RxModeReg, 0x80); // 关闭RX CRC
	Set_BitMask(RxModeReg, 0x08);	// 关闭位接收
	Clear_BitMask(Status2Reg, 0x08);
	Write_Reg(BitFramingReg, 0x07);
	send_buff[0] = 0x26;
	Pcd_SetTimer(1);
	Clear_FIFO();
	result = Pcd_Comm(Transceive, send_buff, 1, rece_buff, &rece_bitlen);
	if ((result == USER_OK) && (rece_bitlen == 2 * 8))
	{
		*pTagType = rece_buff[0];
		*(pTagType + 1) = rece_buff[1];
	}

	return result;
}
/****************************************************************************************/
/*名称：TypeA_WakeUp																	*/
/*功能：TypeA_WakeUp卡片寻卡															*/
/*输入：																				*/
/*       			    			     												*/
/*	       								 												*/
/*输出：																			 	*/
/*	       	pTagType[0],pTagType[1] =ATQA                                         		*/
/*       	USER_OK: 应答正确                                                              	*/
/*	 		USER_ERROR: 应答错误																*/
/****************************************************************************************/
unsigned char TypeA_WakeUp(unsigned char *pTagType)
{
	unsigned char result, send_buff[1], rece_buff[2];
	unsigned int rece_bitlen;
	Clear_BitMask(TxModeReg, 0x80); // 关闭TX CRC
	Clear_BitMask(RxModeReg, 0x80); // 关闭RX CRC
	Set_BitMask(RxModeReg, 0x08);	// 不接收小于4bit的数据
	Clear_BitMask(Status2Reg, 0x08);
	Write_Reg(BitFramingReg, 0x07);
	send_buff[0] = 0x52;
	Pcd_SetTimer(1);
	Clear_FIFO();
	result = Pcd_Comm(Transceive, send_buff, 1, rece_buff, &rece_bitlen);

	if ((result == USER_OK) && (rece_bitlen == 2 * 8))
	{
		*pTagType = rece_buff[0];
		*(pTagType + 1) = rece_buff[1];
	}
	return result;
}

/********************************************************************************************************/
/*名称: Save_UID                                                                     	                */
/*功能: 该函数实现保存卡片收到的序列号                                                  	      		  */
/*												 													     */
/*输入:                                                                                                 */
/*       Bytes: 产生冲突的字节																		 	*/
/*       Bits: 产生冲突的位																			*/
/*       length: 接収到的UID数据长度                                                                    */
/*                                                                                                     	*/
/*输出:                                                                                                	*/
/*	 N/A                                                   		                		*/
/********************************************************************************************************/
void TypeA_Save_UID(unsigned char Bytes, unsigned char Bits, unsigned char length, unsigned char *buff)
{
	unsigned char i;
	unsigned char temp1;
	unsigned char temp2;

	temp2 = buff[0];			 // 后一次接收到的第一个有效UID
	temp1 = picc_uid[Bytes - 1]; // 前一次接收到的最后一个有效UID
	switch (Bits)				 // 更具前一次的冲突位置决定如何合并temp1和tmep2
	{
	case 0:
		temp1 = 0x00;
		Bytes = Bytes + 1;
		break;
	case 1:
		temp2 = temp2 & 0xFE;
		temp1 = temp1 & 0x01;
		break;
	case 2:
		temp2 = temp2 & 0xFC;
		temp1 = temp1 & 0x03;
		break;
	case 3:
		temp2 = temp2 & 0xF8;
		temp1 = temp1 & 0x07;
		break;
	case 4:
		temp2 = temp2 & 0xF0;
		temp1 = temp1 & 0x0F;
		break;
	case 5:
		temp2 = temp2 & 0xE0;
		temp1 = temp1 & 0x1F;
		break;
	case 6:
		temp2 = temp2 & 0xC0;
		temp1 = temp1 & 0x3F;
		break;
	case 7:
		temp2 = temp2 & 0x80;
		temp1 = temp1 & 0x7F;
		break;
	default:
		break;
	}
	// buff[0]=temp2;
	picc_uid[Bytes - 1] = temp1 | temp2; // 结合前后两部分

	for (i = 1; i < length; i++)
	{
		picc_uid[Bytes - 1 + i] = buff[i]; // 将后续字节都拷贝到UID中
	}
}

/********************************************************************************************************/
/*名称: Set_BitFraming                                                               	      	        */
/*功能: 该函数实现对收到的卡片的序列号的判断                                        	               	*/
/*																								        */
/*输入:                                                                                                	*/
/*       bytes: 已知的UID字节数                                                       	             		*/
/*	      bits: 额外的已知UIDbits																				*/
/*                                                                                                     	*/
/*输出:                                                                                                	*/
/*       N/A      											*/
/********************************************************************************************************/
void TypeA_Set_BitFraming(unsigned char bytes, unsigned char bits, unsigned char *NVB)
{
	switch (bytes)
	{
	case 0:
		*NVB = 0x20;
		break;
	case 1:
		*NVB = 0x30;
		break;
	case 2:
		*NVB = 0x40;
		break;
	case 3:
		*NVB = 0x50;
		break;
	case 4:
		*NVB = 0x60;
		break;
	default:
		break;
	}

	switch (bits)
	{
	case 0:
		Write_Reg(BitFramingReg, 0x00);
		break;
	case 1:
		Write_Reg(BitFramingReg, 0x11);
		*NVB = (*NVB | 0x01);
		break;
	case 2:
		Write_Reg(BitFramingReg, 0x22);
		*NVB = (*NVB | 0x02);
		break;
	case 3:
		Write_Reg(BitFramingReg, 0x33);
		*NVB = (*NVB | 0x03);
		break;
	case 4:
		Write_Reg(BitFramingReg, 0x44);
		*NVB = (*NVB | 0x04);
		break;
	case 5:
		Write_Reg(BitFramingReg, 0x55);
		*NVB = (*NVB | 0x05);
		break;
	case 6:
		Write_Reg(BitFramingReg, 0x66);
		*NVB = (*NVB | 0x06);
		break;
	case 7:
		Write_Reg(BitFramingReg, 0x77);
		*NVB = (*NVB | 0x07);
		break;
	default:
		break;
	}
}

/****************************************************************************************/
/*名称：TypeA_Anticollision																*/
/*功能：TypeA_Anticollision卡片防冲突													*/
/*输入：selcode =0x93，0x95，0x97														*/
/*       			    			     												*/
/*	       								 												*/
/*输出：																			 	*/
/*	       	pSnr[0],pSnr[1],pSnr[2],pSnr[3]pSnr[4] =UID                            		*/
/*       	USER_OK: 应答正确                                                              	*/
/*	 		USER_ERROR: 应答错误																*/
/****************************************************************************************/
unsigned char TypeA_Anticollision(unsigned char selcode, unsigned char *pSnr)
{
	unsigned char result, i, send_buff[2], rece_buff[5];
	unsigned int rece_bitlen;
	Clear_BitMask(TxModeReg, 0x80);
	Clear_BitMask(RxModeReg, 0x80);
	Clear_BitMask(Status2Reg, 0x08);
	Write_Reg(BitFramingReg, 0x00);
	Clear_BitMask(CollReg, 0x80);

	send_buff[0] = selcode;
	send_buff[1] = 0x20;
	Pcd_SetTimer(1);
	result = Pcd_Comm(Transceive, send_buff, 2, rece_buff, &rece_bitlen);

	if (result == USER_OK)
	{
		for (i = 0; i < 5; i++)
		{
			*(pSnr + i) = rece_buff[i];
		}
		if (pSnr[4] != (pSnr[0] ^ pSnr[1] ^ pSnr[2] ^ pSnr[3]))
			result = USER_ERROR;
	}
	return result;
}
/****************************************************************************************/
/*名称：TypeA_Select																	*/
/*功能：TypeA_Select卡片选卡															*/
/*输入：selcode =0x93，0x95，0x97														*/
/*      pSnr[0],pSnr[1],pSnr[2],pSnr[3]pSnr[4] =UID 			    			     	*/
/*	       								 												*/
/*输出：																			 	*/
/*	       	pSak[0],pSak[1],pSak[2] =SAK			                            		*/
/*       	USER_OK: 应答正确                                                              	*/
/*	 		USER_ERROR: 应答错误																*/
/****************************************************************************************/
unsigned char TypeA_Select(unsigned char selcode, unsigned char *pSnr, unsigned char *pSak)
{
	unsigned char result, i, send_buff[7], rece_buff[5];
	unsigned int rece_bitlen;
	Write_Reg(BitFramingReg, 0x00);
	Set_BitMask(TxModeReg, 0x80); // 打开TX CRC
	Set_BitMask(RxModeReg, 0x80); // 打开接收RX 的CRC校验
	Clear_BitMask(Status2Reg, 0x08);

	send_buff[0] = selcode; // SEL
	send_buff[1] = 0x70;	// NVB

	for (i = 0; i < 5; i++)
	{
		send_buff[i + 2] = *(pSnr + i);
	}
	send_buff[6] = pSnr[0] ^ pSnr[1] ^ pSnr[2] ^ pSnr[3];
	Pcd_SetTimer(1);
	Clear_FIFO();
	result = Pcd_Comm(Transceive, send_buff, 7, rece_buff, &rece_bitlen);
	if (result == USER_OK)
	{
		*pSak = rece_buff[0];
	}
	return result;
}
/****************************************************************************************/
/*名称：TypeA_Halt																		*/
/*功能：TypeA_Halt卡片停止																*/
/*输入：																				*/
/*       			    			     												*/
/*	       								 												*/
/*输出：																			 	*/
/*	       											                            		*/
/*       	USER_OK: 应答正确                                                              	*/
/*	 		USER_ERROR: 应答错误																*/
/****************************************************************************************/
unsigned char TypeA_Halt(void)
{
	unsigned char result, send_buff[2], rece_buff[1];
	unsigned int rece_bitlen;
	send_buff[0] = 0x50;
	send_buff[1] = 0x00;

	Write_Reg(BitFramingReg, 0x00);
	Set_BitMask(TxModeReg, 0x80);
	Set_BitMask(RxModeReg, 0x80);
	Clear_BitMask(Status2Reg, 0x08);
	Pcd_SetTimer(1);
	Clear_FIFO();
	result = Pcd_Comm(Transmit, send_buff, 2, rece_buff, &rece_bitlen);
	return result;
}
/****************************************************************************************/
/*名称：TypeA_CardActive																*/
/*功能：TypeA_CardActive卡片激活														*/
/*输入：																				*/
/*       			    			     												*/
/*	       								 												*/
/*输出：	pTagType[0],pTagType[1] =ATQA 											 	*/
/*	       	pSnr[0],pSnr[1],pSnr[2],pSnr[3]pSnr[4] =UID 		                   		*/
/*	       	pSak[0],pSak[1],pSak[2] =SAK			                            		*/
/*       	USER_OK: 应答正确                                                              	*/
/*	 		USER_ERROR: 应答错误																*/
/****************************************************************************************/
unsigned char TypeA_CardActive(unsigned char *pTagType, unsigned char *pSnr, unsigned char *pSak)
{
	unsigned char result;
	Set_Rf(3); // turn on radio
	Pcd_ConfigISOType(0);
	result = TypeA_Request(pTagType); // 寻卡 Standard	 send request command Standard mode
	if (result != USER_OK)
	{
		return USER_ERROR;
	}
	if ((pTagType[0] & 0xC0) == 0x00) // M1卡,ID号只有4位
	{
		result = TypeA_Anticollision(0x93, pSnr);
		if (result == USER_ERROR)
		{
			return USER_ERROR;
		}
		result = TypeA_Select(0x93, pSnr, pSak);
		if (result == USER_ERROR)
		{
			return USER_ERROR;
		}
	}
	if ((pTagType[0] & 0xC0) == 0x40) // ID号有7位
	{
		result = TypeA_Anticollision(0x93, pSnr);
		if (result == USER_ERROR)
		{
			return USER_ERROR;
		}
		result = TypeA_Select(0x93, pSnr, pSak);
		if (result == USER_ERROR)
		{
			return USER_ERROR;
		}
		result = TypeA_Anticollision(0x95, pSnr + 5);
		if (result == USER_ERROR)
		{
			return USER_ERROR;
		}
		result = TypeA_Select(0x95, pSnr + 5, pSak + 1);
		if (result == USER_ERROR)
		{
			return USER_ERROR;
		}
	}
	if ((pTagType[0] & 0xC0) == 0x80) // ID号有10位
	{
		result = TypeA_Anticollision(0x93, pSnr);
		if (result == USER_ERROR)
		{
			return USER_ERROR;
		}
		result = TypeA_Select(0x93, pSnr, pSak);
		if (result == USER_ERROR)
		{
			return USER_ERROR;
		}
		result = TypeA_Anticollision(0x95, pSnr + 5);
		if (result == USER_ERROR)
		{
			return USER_ERROR;
		}
		result = TypeA_Select(0x95, pSnr + 5, pSak + 1);
		if (result == USER_ERROR)
		{
			return USER_ERROR;
		}
		result = TypeA_Anticollision(0x97, pSnr + 10);
		if (result == USER_ERROR)
		{
			return USER_ERROR;
		}
		result = TypeA_Select(0x97, pSnr + 10, pSak + 2);
		if (result == USER_ERROR)
		{
			return USER_ERROR;
		}
	}
	if (result == USER_OK)
		Off_Rf_Delay = OFF_RF_DELAY;
	return result;
}
