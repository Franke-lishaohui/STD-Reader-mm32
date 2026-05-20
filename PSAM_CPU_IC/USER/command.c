#include "main.h"

char HTbuf[] = {0x04, 0x01}; // 硬件版本

// 新版本硬件，
char Ver[] = "3G-Reader-MM32-2026052016-CST";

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
// 各命令处理函数实现

// APDU 透传指令
void deal_cmd_0x31(uint8_t *buff)
{
    uint8_t err1 = 0;
   
    if (g_CPU_card_rats == 0 || g_card_leaved == 1)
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
}

// PSAM 透传指令
void deal_cmd_0x32(uint8_t *buff)
{
    uint8_t err1 = PSAMDataExchangeCheck(buff);
    if (err1 == USER_OK)
    {
        UART1_Send_WEDS(buff + 5, 0x32, buff[2]);
    }
    else
    {
        UART1_Send_WEDS(&Answerbuf[3], 0, 1);
    }
}

// 获取版本指令
void deal_cmd_0x33(uint8_t *buff)
{
    if (buff[2] != 0x03)
    {
        UART1_Send_WEDS(&Answerbuf[3], 0, 1);
    }
    else
    {
        UART1_Send_WEDS(Ver, 0x33, strlen(Ver));
    }
}

// 复位指令
void deal_cmd_0x3A(uint8_t *buff)
{
    int i = 0;
    if (buff[2] != 0x03)
    {
        UART1_Send_WEDS(&Answerbuf[3], 0, 1);
    }
    else if (buff[5] == 0x11)
    {
        UART1_Send_WEDS(HTbuf, 0x3A, 2);
        for (i = 0; i < 3; i++)
        {
            DELAY_Ms(1000);
            Feed_IDOG();
        }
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
}

// 获取和设置读卡模式指令
void deal_cmd_0x44(uint8_t *buff)
{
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
}

// 主动寻卡指令
void deal_cmd_0x61(uint8_t *buff)
{
    uint8_t err1 = 0;
    uint8_t len = 0;
    uint8_t buff1[50];

    if (buff[5] == 0x94)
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
    }
    else if (buff[5] == 0x95)
    {
        err1 = TypeA_CardActive(picc_atqa, picc_uid, picc_sak, 0x01);
        if (err1 == USER_OK)
        {
            User_Card_Uid();
            err1 = CPU_CARD_Rats(0x02, 0x80, &len, buff1);
            if (err1 == USER_OK)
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
    }
    else if (buff[5] == 0x9A)
    {
        UART1_Send_WEDS(&Answerbuf[4], 0, 1);
    }
    else
    {
        UART1_Send_WEDS(&Answerbuf[3], 0, 1);
    }
}

// CPU卡复位指令
void deal_cmd_0x62(uint8_t *buff)
{
    uint8_t err1 = 0;
    uint8_t len = 0;
    uint8_t buff1[50];

    err1 = TypeA_CardActive(picc_atqa, picc_uid, picc_sak, 0x01);
    if (err1 == USER_OK)
    {
        if (CPU_CARD_Rats(0x02, 0x80, &len, buff1) == USER_OK)
        {
            g_CPU_card_rats = 1;
            User_Card_Uid();
            buff1[0] = USER_CARD.UID.len;
            memcpy(buff1 + 1, USER_CARD.UID.Uid, USER_CARD.UID.len);
            
            buff1[USER_CARD.UID.len + 1] = len;
            memcpy(buff1 + USER_CARD.UID.len + 2, buff1, len);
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
}

// 读IC卡块指令（先认证）
void deal_cmd_0x80(uint8_t *buff)
{
    uint8_t err1 = 0;
    uint8_t buff1[50];

    if (g_card_leaved)
    {
        UART1_Send_WEDS(&Answerbuf[2], 0, 1);
        return;
    }
    Read_Card_Timer = READ_CARD_TIME;

    if (buff[2] == 0x0F)
    {
        uid_exchange(buff + 5, 4);
        if ((err1 = Mifare_Auth(buff[11], buff[9], buff + 12, buff + 5)) == USER_OK)
        {
            if ((err1 = Mifare_Blockread(buff[9] * 4 + buff[10], buff1)) == USER_OK)
            {
                UART1_Send_WEDS(buff1, 0x80, 16);
            }
        }
    }
    else if (buff[2] == 0x12)
    {
        uid_exchange(buff + 5, 7);
        if ((err1 = Mifare_Auth(buff[14], buff[12], buff + 15, buff + 5)) == USER_OK)
        {
            if ((err1 = Mifare_Blockread(buff[12] * 4 + buff[13], buff1)) == USER_OK)
            {
                UART1_Send_WEDS(buff1, 0x80, 16);
            }
        }
    }
    else
    {
        UART1_Send_WEDS(&Answerbuf[3], 0, 1);
        return;
    }

    if (err1 != USER_OK)
    {
        UART1_Send_WEDS(&Answerbuf[1], 0, 1);
    }
}

// 读IC卡片读块操作
void deal_cmd_0x82(uint8_t *buff)
{
    uint8_t err1 = 0;
    uint8_t buff1[50];

    if (g_card_leaved)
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
    else if (buff[2] == 0x0B)
    {
        if ((err1 = Mifare_Blockread(buff[12] * 4 + buff[13], buff1)) == USER_OK)
        {
            UART1_Send_WEDS(buff1, 0x82, 16);
        }
    }
    else
    {
        UART1_Send_WEDS(&Answerbuf[3], 0, 1);
        return;
    }

    if (err1 != USER_OK)
    {
        UART1_Send_WEDS(&Answerbuf[1], 0, 1);
    }
}

void deal_cmd_0x81(uint8_t *buff)
{
    uint8_t err1 = 0;

    if (g_card_leaved)
    {
        UART1_Send_WEDS(&Answerbuf[2], 0, 1);
        return;
    }
    Read_Card_Timer = READ_CARD_TIME;

    if (buff[2] == 0x1F)
    {
        uid_exchange(buff + 5, 4);
        if ((err1 = Mifare_Auth(buff[11], buff[9], buff + 12, buff + 5)) == USER_OK)
        {
            err1 = Mifare_Blockwrite(buff[9] * 4 + buff[10], buff + 18);
        }
    }
    else if (buff[2] == 0x22)
    {
        uid_exchange(buff + 5, 7);
        if ((err1 = Mifare_Auth(buff[14], buff[12], buff + 15, buff + 5)) == USER_OK)
        {
            err1 = Mifare_Blockwrite(buff[12] * 4 + buff[13], buff + 21);
        }
    }
    else
    {
        UART1_Send_WEDS(&Answerbuf[3], 0, 1);
        return;
    }

    if (err1 == USER_OK)
    {
        UART1_Send_WEDS(&Answerbuf[0], 0, 1);
    }
    else
    {
        UART1_Send_WEDS(&Answerbuf[1], 0, 1);
    }
}

void deal_cmd_0x83(uint8_t *buff)
{
    uint8_t err1 = 0;

    if (g_card_leaved)
    {
        UART1_Send_WEDS(&Answerbuf[2], 0, 1);
        return;
    }
    Read_Card_Timer = READ_CARD_TIME;

    if (buff[2] == 0x18)
    {
        err1 = Mifare_Blockwrite(buff[9] * 4 + buff[10], buff + 11);
    }
    else if (buff[2] == 0x1B)
    {
        err1 = Mifare_Blockwrite(buff[9] * 4 + buff[10], buff + 14);
    }
    else
    {
        UART1_Send_WEDS(&Answerbuf[3], 0, 1);
        return;
    }

    if (err1 == USER_OK)
    {
        UART1_Send_WEDS(&Answerbuf[0], 0, 1);
    }
    else
    {
        UART1_Send_WEDS(&Answerbuf[1], 0, 1);
    }
}

// 通讯指令处理流程
void Deal_Comm_cmd(void)
{
    uint8_t buff[200] = {0};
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
    case 0x31:
        deal_cmd_0x31(buff);
        break;
    case 0x32:
        deal_cmd_0x32(buff);
        break;
    case 0x33:
        deal_cmd_0x33(buff);
        break;
    case 0x3A:
        deal_cmd_0x3A(buff);
        break;
    case 0x44:
        deal_cmd_0x44(buff);
        break;
    case 0x61:
        deal_cmd_0x61(buff);
        break;
    case 0x62:
        deal_cmd_0x62(buff);
        break;
    case 0x80:
        deal_cmd_0x80(buff);
        break;
    case 0x82:
        deal_cmd_0x82(buff);
        break;
    case 0x81:
        deal_cmd_0x81(buff);
        break;
    case 0x83:
        deal_cmd_0x83(buff);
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
