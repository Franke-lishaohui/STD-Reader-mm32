#include "cpu_card.h" //
#include "User_Uart.h"
#include "fm175xx.h"
#include "include.h"
#include "type_a.h"
#include <string.h>

struct CPU_CARD_STR CPU_CARD_data;
#define CPU_Card_Debug 0

/****************************************************************/
/*名称: CPU_CARD_Rats 													*/
/*功能: 该函数实现转入APDU命令格式处理	CPU card reset			*/
/*输入: Crad_Pcb byte :PCB 									    */
/*		Fsdi_Cid byte bit8-bit5：FSDI, bit4-bit0 ：CID  			*/
/*		Fsdi_Cid 通常取值为0x51，即FSDI为64字节，CID=0x01			*/
/*输出:															*/
/*		rece_len：接收的数据长度								*/
/*		buff：接收的数据指针									*/
/* USER_OK: 应答正确													*/
/* USER_ERROR: 应答错误												*/
/****************************************************************/
unsigned char CPU_CARD_Rats(unsigned char Crad_Pcb, unsigned char Fsdi_Cid, unsigned char *rece_len, unsigned char *rece_buff)
{
	unsigned char result, send_byte[2], offset;
	unsigned int rece_bitlen;
	CPU_CARD_data.FWT = 3; // 10;//FWT默认值约为10ms
	Pcd_SetTimer(CPU_CARD_data.FWT);
	send_byte[0] = 0xE0;				 // Start byte
	send_byte[1] = Fsdi_Cid;			 // 通常默认值为0x51,标示最长的帧64字节
	CPU_CARD_data.CID = Fsdi_Cid & 0x0f; // 如有CID
	CPU_CARD_data.PCB = Crad_Pcb;		 // 通常默认值为0x02

	result = Pcd_Comm(Transceive, send_byte, 2, rece_buff, &rece_bitlen);
	*rece_len = rece_bitlen / 8;
	if ((result == USER_OK) && (*rece_len == rece_buff[0]))
	{
		offset = 0;
		CPU_CARD_data.ATS.TL = *rece_buff;
		CPU_CARD_data.ATS.T0 = *(rece_buff + 1);

		CPU_CARD_data.ATS.FSCI = CPU_CARD_data.ATS.T0 & 0x0F;
		CPU_CARD_data.FSD = CPU_CARD_FSD(CPU_CARD_data.ATS.FSCI);

		if (CPU_CARD_data.ATS.T0 & 0x40)
		{
			CPU_CARD_data.ATS.TA1 = *(rece_buff + 2 + offset);
			offset++;
		}
		else
		{
			CPU_CARD_data.ATS.TA1 = 0;
		}
		if (CPU_CARD_data.ATS.T0 & 0x20)
		{
			CPU_CARD_data.ATS.TB1 = *(rece_buff + 2 + offset);
			CPU_CARD_data.ATS.FWI = (CPU_CARD_data.ATS.TB1 & 0xF0) >> 4;
			CPU_CARD_data.FWT = CPU_CARD_FWT(CPU_CARD_data.ATS.FWI);
			CPU_CARD_data.ATS.SFGI = CPU_CARD_data.ATS.TB1 & 0x0F;
			offset++;
		}
		else
		{
			CPU_CARD_data.ATS.TB1 = 0;
		}
		if (CPU_CARD_data.ATS.T0 & 0x10)
		{
			CPU_CARD_data.ATS.TC1 = *(rece_buff + 2 + offset);
			offset++;
		}
		else
		{
			CPU_CARD_data.ATS.TC1 = 0;
		}
	}
	else
		result = USER_ERROR;
	return result;
}
/****************************************************************/
/*名称: CPU_CARD_PPS 													*/
/*功能: 														*/
/*输入: PPSS byte, PPS0 byte, PPS1 byte							*/
/*输出:															*/
/*		rece_len：接收的数据长度								*/
/*		buff：接收的数据指针									*/
/* USER_OK: 应答正确													*/
/* USER_ERROR: 应答错误												*/
/****************************************************************/
unsigned char CPU_CARD_PPS(unsigned char pps0, unsigned char pps1, unsigned char *rece_len, unsigned char *rece_buff)
{
	unsigned char result, send_byte[3];
	unsigned int rece_bitlen;
	Pcd_SetTimer(CPU_CARD_data.FWT);
	send_byte[0] = 0xD0 | CPU_CARD_data.CID; // ppss byte
	send_byte[1] = pps0;					 // pps0 byte
	// 106K: pps0=0x11(pps1存在),pps1=0x00(DSI:00,DRI:00)
	// 212K: pps0=0x11(pps1存在),pps1=0x05(DSI:01,DRI:01)
	// 424K:	pps0=0x11(pps1存在),pps1=0x0A(DSI:10,DRI:10)
	if ((pps0 & 0x10) == 0x10)
	{
		send_byte[2] = pps1; // pps1 byte
		result = Pcd_Comm(Transceive, send_byte, 3, rece_buff, &rece_bitlen);
	}
	else
	{
		result = Pcd_Comm(Transceive, send_byte, 2, rece_buff, &rece_bitlen);
	}
	if (result == USER_OK)
		*rece_len = rece_bitlen / 8;
	else
		*rece_len = 0;
	return result;
}

void CPU_CARD_PCB_CONVER(void)
{
	CPU_CARD_data.PCB = CPU_CARD_data.PCB ^ 0x01; // 设置块号变换
	return;
}

/****************************************************************/
/*名称: CPU_CARD_TPDU						*/
/*功能: CPU命令操作												*/
/*输入:															*/
/*																*/
/*		send_len:发送的指令长度 								*/
/*		send_buff:发送的指令数据指针	 						*/
/*																*/
/*输出:响应长度													*/
/*		rece_len：接收的数据长度								*/
/*		rece_buff：接收的数据指针								*/
/* 		USER_OK: 应答正确											*/
/* 		USER_ERROR: 应答错误											*/
/****************************************************************/
unsigned char CPU_CARD_TPDU(unsigned char send_len, unsigned char *send_buff, unsigned char *rece_len, unsigned char *rece_buff)
{
	unsigned char result;
	unsigned int rece_bitlen;

	Pcd_SetTimer(CPU_CARD_data.FWT);
	result = Pcd_Comm(Transceive, send_buff, send_len, rece_buff, &rece_bitlen);
	if (result == USER_OK)
		*rece_len = rece_bitlen / 8;
	else
		*rece_len = 0;
	return result;
}
/****************************************************************/
/*名称: CPU_CARD_I_Block						*/
/*功能: CPU命令操作(I block)									*/
/*输入:															*/
/*																*/
/*		send_len:发送的指令长度 								*/
/*		send_buff:发送的指令数据指针	 						*/
/*																*/
/*输出:响应长度													*/
/*		rece_len：接收的数据长度								*/
/*		rece_buff：接收的数据指针								*/
/* 		USER_OK: 应答正确											*/
/* 		USER_ERROR: 应答错误											*/
/****************************************************************/
unsigned char CPU_CARD_I_Block(unsigned char send_len, unsigned char *send_buff, unsigned char *rece_len, unsigned char *rece_buff)
{
	unsigned char result, i, tpdu_tx_len;
	unsigned int rece_bitlen;

CPU_I_BLOCK_START:
	Pcd_SetTimer(CPU_CARD_data.FWT);
	if (CPU_CARD_data.PCB & 0x08) // cid存在
	{
		memmove(send_buff + 2, send_buff, send_len);
		memcpy(send_buff, &CPU_CARD_data.PCB, 1);	  // pcb字节
		memcpy(send_buff + 1, &CPU_CARD_data.CID, 1); // cid字节
		tpdu_tx_len = send_len + 2;
	}
	else
	{
		memmove(send_buff + 1, send_buff, send_len);
		memcpy(send_buff, &CPU_CARD_data.PCB, 1); // pcb字节
		tpdu_tx_len = send_len + 1;
	}
	result = Pcd_Comm(Transceive, send_buff, tpdu_tx_len, rece_buff, &rece_bitlen);

	if (result == USER_OK)
	{
		CPU_CARD_data.PCB = *rece_buff;
		if ((CPU_CARD_data.PCB & 0xF0) == 0xF0) // WTX S块
		{
			if (CPU_CARD_data.PCB & 0x08)
				CPU_CARD_data.WTXM = *(rece_buff + 2);
			else
				CPU_CARD_data.WTXM = *(rece_buff + 1);
		}
		*rece_len = rece_bitlen / 8;
		return USER_OK;
	}
	else
	{
		for (i = 0; i < 3; i++)
		{
			result = CPU_CARD_NAK(rece_len, rece_buff);
			if (result == USER_OK)
			{
				CPU_CARD_data.PCB = *rece_buff;

				if ((CPU_CARD_data.PCB & 0xF0) == 0xA0) // 收到ACK
				{

					CPU_CARD_data.PCB = CPU_CARD_data.PCB & 0x0F;
					CPU_CARD_PCB_CONVER();
					goto CPU_I_BLOCK_START;
				}

				if ((CPU_CARD_data.PCB & 0xF0) == 0xF0) // 收到WTX
				{
					if (CPU_CARD_data.PCB & 0x08)
						CPU_CARD_data.WTXM = *(rece_buff + 2);
					else
						CPU_CARD_data.WTXM = *(rece_buff + 1);
				}

				return USER_OK;
			}
		}
	}
	*rece_len = 0;
	return USER_ERROR;
}
/****************************************************************/
/*名称: CPU_CARD_R_Block						*/
/*功能: CPU命令操作(R block)									*/
/*输入:															*/
/*																*/
/*																*/
/*输出:响应长度													*/
/*		rece_len：接收的数据长度								*/
/*		rece_buff：接收的数据指针								*/
/* 		USER_OK: 应答正确											*/
/* 		USER_ERROR: 应答错误											*/
/****************************************************************/

unsigned char CPU_CARD_R_Block(unsigned char *rece_len, unsigned char *rece_buff)
{
	unsigned char send_buff[2], result, i;
	unsigned int rece_bitlen;

CPU_R_BLOCK_START:
	Pcd_SetTimer(CPU_CARD_data.FWT);

	if (CPU_CARD_data.PCB & 0x08) // 判断是否有CID字节
	{
		send_buff[0] = (CPU_CARD_data.PCB & 0x0F) | 0xA0;
		send_buff[1] = CPU_CARD_data.CID;
		result = Pcd_Comm(Transceive, send_buff, 2, rece_buff, &rece_bitlen);
	}
	else
	{
		send_buff[0] = (CPU_CARD_data.PCB & 0x0F) | 0xA0;
		result = Pcd_Comm(Transceive, send_buff, 1, rece_buff, &rece_bitlen);
	}

	if (result == USER_OK)
	{
		CPU_CARD_data.PCB = *rece_buff;
		if ((CPU_CARD_data.PCB & 0xF0) == 0xA0) // 收到ACK
		{
			CPU_CARD_data.PCB = CPU_CARD_data.PCB & 0x0F;
			CPU_CARD_PCB_CONVER();
			goto CPU_R_BLOCK_START;
		}

		if ((CPU_CARD_data.PCB & 0xF0) == 0xF0) // 收到WTX
		{
			if (CPU_CARD_data.PCB & 0x08)
				CPU_CARD_data.WTXM = *(rece_buff + 2);
			else
				CPU_CARD_data.WTXM = *(rece_buff + 1);
		}
		CPU_CARD_PCB_CONVER();
		*rece_len = rece_bitlen / 8;
		return USER_OK;
	}
	else
	{

		for (i = 0; i < 3; i++)
		{
			result = CPU_CARD_NAK(rece_len, rece_buff);
			if (result == USER_OK)
			{
				CPU_CARD_data.PCB = *rece_buff;
				if ((CPU_CARD_data.PCB & 0xF0) == 0xF0) // WTX
				{
					if (CPU_CARD_data.PCB & 0x08)
						CPU_CARD_data.WTXM = *(rece_buff + 2);
					else
						CPU_CARD_data.WTXM = *(rece_buff + 1);
				}
				CPU_CARD_PCB_CONVER();
				*rece_len = rece_bitlen / (unsigned int)8;
				return USER_OK;
			}
		}
	}
	*rece_len = 0;
	return USER_ERROR;
}
/****************************************************************/
/*名称: CPU_CARD_WTX						*/
/*功能: CPU命令操作(S block,WTX)								*/
/*输入:															*/
/*																*/
/*		pcb_byte:设置PCB字节									*/
/*																*/
/*输出:响应长度													*/
/*		rece_len：接收的数据长度								*/
/*		rece_buff：接收的数据指针								*/
/* 		USER_OK: 应答正确											*/
/* 		USER_ERROR: 应答错误											*/
/****************************************************************/
unsigned char CPU_CARD_WTX(unsigned char wtxm, unsigned char *rece_len, unsigned char *rece_buff)
{
	unsigned char send_buff[3], result;
	unsigned int rece_bitlen;
	Pcd_SetTimer(CPU_CARD_data.FWT);
	send_buff[0] = CPU_CARD_data.PCB;
	if (send_buff[0] & 0x08) // 判断是否有CID字节
	{
		send_buff[1] = CPU_CARD_data.CID;
		send_buff[2] = wtxm;
		result = Pcd_Comm(Transceive, send_buff, 3, rece_buff, &rece_bitlen);
	}
	else
	{
		send_buff[1] = wtxm;
		result = Pcd_Comm(Transceive, send_buff, 2, rece_buff, &rece_bitlen);
	}
	if (result == USER_OK)
		*rece_len = rece_bitlen / 8;
	else
		*rece_len = 0;
	return result;
}

/****************************************************************/
/*名称: CPU_CARD_BaudRate_Set								*/
/*功能: 调整通信波特率											*/
/*输入:															*/
/*		mode=0 接收发送波特率106kbps							*/
/*		mode=1 接收发送波特率212kbps							*/
/*		mode=2 接收发送波特率424kbps	 						*/
/*																*/
/*输出:响应长度													*/
/* 		USER_OK: 应答正确											*/
/* 		USER_ERROR: 应答错误											*/
/****************************************************************/
unsigned char CPU_CARD_BaudRate_Set(unsigned char mode) // mode=0:106Kbps;1:212Kpbs;2:424Kpbs
{
	Clear_BitMask(TxModeReg, 0x70);
	Clear_BitMask(RxModeReg, 0x70);
	switch (mode)
	{
	case 0: // 106kbps
		Set_BitMask(TxModeReg, 0x00);
		Set_BitMask(RxModeReg, 0x00);
		Write_Reg(ModWidthReg, 0x26);
		break;
	case 1: // 212kbps
		Set_BitMask(TxModeReg, 0x10);
		Set_BitMask(RxModeReg, 0x10);
		Write_Reg(ModWidthReg, 0x13);
		break;
	case 2: // 424kbps
		Set_BitMask(TxModeReg, 0x20);
		Set_BitMask(RxModeReg, 0x20);
		Write_Reg(ModWidthReg, 0x09);
		break;
	case 3: // 848kbps
		Set_BitMask(TxModeReg, 0x30);
		Set_BitMask(RxModeReg, 0x30);
		Write_Reg(ModWidthReg, 0x04);
		break;
	}
	return USER_OK;
}
/****************************************************************/
/*名称: CPU_CARD_Deselect					*/
/*功能: CPU命令操作(S block,Deselect)							*/
/*输入:															*/
/*																*/
/*		pcb_byte:设置PCB字节									*/
/*																*/
/*输出:响应长度													*/
/* 		USER_OK: 应答正确											*/
/* 		USER_ERROR: 应答错误											*/
/****************************************************************/
unsigned char CPU_CARD_Deselect(void)
{
	unsigned char result, send_buff[2], rece_buff[2];
	unsigned int rece_bitlen;
	Pcd_SetTimer(CPU_CARD_data.FWT);
	CPU_CARD_data.PCB = 0xC2 | (CPU_CARD_data.PCB & 0x08); // PCB=CA或者PCB=C2，为Deselect命令
	send_buff[0] = CPU_CARD_data.PCB;
	if (CPU_CARD_data.PCB & 0x08)
	{
		send_buff[1] = CPU_CARD_data.CID;
		result = Pcd_Comm(Transceive, send_buff, 2, rece_buff, &rece_bitlen);
	}
	else
	{
		result = Pcd_Comm(Transceive, send_buff, 1, rece_buff, &rece_bitlen);
	}

	if ((result == USER_OK) && (rece_buff[0] == CPU_CARD_data.PCB))
		return USER_OK;
	else
		return USER_ERROR;
}

unsigned char CPU_CARD_FSD(unsigned char fsdi)
{
	unsigned char fsd;
	switch (fsdi & 0x0F)
	{
	case 0:
		fsd = 14; // 协议定义为16，需要减去2个字节CRC，设置为14
		break;
	case 1:
		fsd = 22;
		break;
	case 2:
		fsd = 30;
		break;
	case 3:
		fsd = 38;
		break;
	case 4:
		fsd = 46;
		break;
	case 5:
		fsd = 62;
		break;
	case 6:
		fsd = 94;
		break;
	case 7:
		fsd = 126;
		break;
	case 8:
		fsd = 254;
		break;
	default:
		fsd = 255;
		break;
	}
	return fsd;
}

unsigned int CPU_CARD_FWT(unsigned char fwi)
{
	unsigned int fwt;
	switch (fwi & 0x0F)
	{
	case 0:
		fwt = 1; // 协议定义为302us，这里设置为1ms（由于定时函数设置最小值为1ms）
		break;
	case 1:
		fwt = 1; // 604us
		break;
	case 2:
		fwt = 1; // 1208us
		break;
	case 3:
		fwt = 3; // 2416us
		break;
	case 4:
		fwt = 5; // 4833us
		break;
	case 5:
		fwt = 10; // 9666us
		break;
	case 6:
		fwt = 20; // 19332us
		break;
	case 7:
		fwt = 40; // 38664us
		break;
	case 8:
		fwt = 80; // 77328us
		break;
	case 9:
		fwt = 155; // 154657us
		break;
	case 10:
		fwt = 310; // 309314us
		break;
	case 11:
		fwt = 619; // 618628us
		break;
	case 12:
		fwt = 1238; // 1237257us
		break;
	case 13:
		fwt = 2475; // 2474515us
		break;
	case 14:
		fwt = 4950; // 4949031us
		break;
	default:
		fwt = 5;
		break;
	}
	return fwt;
}

unsigned char CPU_CARD_NAK(unsigned char *rece_len, unsigned char *rece_buff)
{
	unsigned char send_buff[2], result;
	unsigned int rece_bitlen;
	Pcd_SetTimer(CPU_CARD_data.FWT);

	if (CPU_CARD_data.PCB & 0x08) // 判断是否有CID字节
	{
		send_buff[0] = (CPU_CARD_data.PCB & 0x0F) | 0xB0;
		send_buff[1] = CPU_CARD_data.CID;
		result = Pcd_Comm(Transceive, send_buff, 2, rece_buff, &rece_bitlen);
	}
	else
	{
		send_buff[0] = (CPU_CARD_data.PCB & 0x0F) | 0xB0;
		result = Pcd_Comm(Transceive, send_buff, 1, rece_buff, &rece_bitlen);
	}
	if (result == USER_OK)
	{
		CPU_CARD_data.PCB = *rece_buff;
		if ((CPU_CARD_data.PCB & 0xF0) == 0xF0) // WTX
		{
			if (CPU_CARD_data.PCB & 0x08)
				CPU_CARD_data.WTXM = *(rece_buff + 2);
			else
				CPU_CARD_data.WTXM = *(rece_buff + 1);
		}

		*rece_len = rece_bitlen / 8;
	}
	else
		*rece_len = 0;
	return result;
}

unsigned char CPU_CARD_ACK(unsigned char *rece_len, unsigned char *rece_buff)
{
	unsigned char send_buff[2], result;
	unsigned int rece_bitlen;
	Pcd_SetTimer(CPU_CARD_data.FWT);

	if (CPU_CARD_data.PCB & 0x08) // 判断是否有CID字节
	{
		send_buff[0] = (CPU_CARD_data.PCB & 0x0F) | 0xA0;
		send_buff[1] = CPU_CARD_data.CID;
		result = Pcd_Comm(Transceive, send_buff, 2, rece_buff, &rece_bitlen);
	}
	else
	{
		send_buff[0] = (CPU_CARD_data.PCB & 0x0F) | 0xA0;
		result = Pcd_Comm(Transceive, send_buff, 1, rece_buff, &rece_bitlen);
	}
	if (result == USER_OK)
	{
		CPU_CARD_data.PCB = *rece_buff;
		if ((CPU_CARD_data.PCB & 0xF0) == 0xF0) // WTX
		{
			if (CPU_CARD_data.PCB & 0x08)
				CPU_CARD_data.WTXM = *(rece_buff + 2);
			else
				CPU_CARD_data.WTXM = *(rece_buff + 1);
		}

		*rece_len = rece_bitlen / 8;
	}
	else
		*rece_len = 0;
	return result;
}
