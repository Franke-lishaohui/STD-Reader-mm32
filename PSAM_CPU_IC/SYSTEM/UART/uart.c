////////////////////////////////////////////////////////////////////////////////
/// @file    uart.c
/// @author  AE TEAM
/// @brief   THIS FILE PROVIDES ALL THE SYSTEM FUNCTIONS.
////////////////////////////////////////////////////////////////////////////////
/// @attention
///
/// THE EXISTING FIRMWARE IS ONLY FOR REFERENCE, WHICH IS DESIGNED TO PROVIDE
/// CUSTOMERS WITH CODING INFORMATION ABOUT THEIR PRODUCTS SO THEY CAN SAVE
/// TIME. THEREFORE, MINDMOTION SHALL NOT BE LIABLE FOR ANY DIRECT, INDIRECT OR
/// CONSEQUENTIAL DAMAGES ABOUT ANY CLAIMS ARISING OUT OF THE CONTENT OF SUCH
/// HARDWARE AND/OR THE USE OF THE CODING INFORMATION CONTAINED HEREIN IN
/// CONNECTION WITH PRODUCTS MADE BY CUSTOMERS.
///
/// <H2><CENTER>&COPY; COPYRIGHT MINDMOTION </CENTER></H2>
////////////////////////////////////////////////////////////////////////////////

// Define to prevent recursive inclusion
#define _UART_C_

// Files includes
#include <stdio.h>
#include "uart.h"
#include "hal_conf.h"

__IO uint8_t CmdRdData[RDDATAMAX];
__IO uint8_t RdDataHead;
__IO uint8_t RdDataTail;

////////////////////////////////////////////////////////////////////////////////
/// @addtogroup MM32_Hardware_Abstract_Layer
/// @{

////////////////////////////////////////////////////////////////////////////////
/// @addtogroup UART
/// @{

////////////////////////////////////////////////////////////////////////////////
/// @addtogroup UART_Exported_Functions
/// @{

#ifdef __GNUC__

#define PUTCHAR_PROTOTYPE s32 __io_putchar(s32 ch)
#else
#define PUTCHAR_PROTOTYPE s32 fputc(s32 ch, FILE *f)

#endif

#ifdef USE_IAR
PUTCHAR_PROTOTYPE {
    while((UART1->CSR & UART_IT_TXIEN) == 0); //The loop is sent until it is finished
    UART1->TDR = (ch & (u16)0x00FF);
    return ch;
}

#else
void _sys_exit(s32 x)
{
    x = x;
}
//redefine fputcfunction
s32 fputc(s32 ch, FILE* f)
{
    while((UART1->CSR & UART_IT_TXIEN) == 0); //The loop is sent until it is finished
    UART1->TDR = (ch & (u16)0x00FF);
    return ch;
}

#endif

void Send(u16 ch)
{
    while((UART1->CSR & UART_IT_TXIEN) == 0); //The loop is sent until it is finished
    UART1->TDR = (ch & (u16)0x00FF);    
}
// 0:成功 1:失败 2:校验错误 3:未能识别 4:无法执行
char Answerbuf[] = {CMD_00H_SUCCESS, 
    CMD_00H_INSTRUCT_FAULT, 
    CMD_00H_VERIFY_FAULT,
    CMD_00H_NO_INSTRUCT, 
    CMD_00H_NO_RUN
};

void UART1_Init(u32 baudrate)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    UART_InitTypeDef UART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB1PeriphClockCmd(RCC_APB1ENR_UART1, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBENR_GPIOA, ENABLE);

    GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_1);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource12, GPIO_AF_1);

    UART_StructInit(&UART_InitStructure);
    UART_InitStructure.UART_BaudRate = baudrate;
    UART_InitStructure.UART_WordLength = UART_WordLength_8b;
    UART_InitStructure.UART_StopBits = UART_StopBits_1;
    UART_InitStructure.UART_Parity = UART_Parity_No;
    UART_InitStructure.UART_HardwareFlowControl = UART_HardwareFlowControl_None;
    UART_InitStructure.UART_Mode = UART_GCR_TX | UART_GCR_RX;
    UART_Init(UART1, &UART_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel = UART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStructure.NVIC_IRQChannelPriority = 0;
    NVIC_Init(&NVIC_InitStructure);

    UART_ITConfig(UART1, UART_IT_RXIEN, ENABLE);
    NVIC_EnableIRQ(UART1_IRQn);

    UART_Cmd(UART1, ENABLE);

    // UART1_TX   GPIOA.12
    GPIO_StructInit(&GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // UART1_RX    GPIOA.3
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
}

void UART1_IRQHandler(void)
{
    u8 r_data = 0;
    if (UART_GetITStatus(UART1, UART_IT_RXIEN) != RESET)
    {
        r_data = UART_ReceiveData(UART1) & 0xff;
        CmdRdData[RdDataHead] = r_data;
        RdDataHead++;
        RdDataHead %= RDDATAMAX;
    }
}
////////////////////////////////////////////////////////
//  函数名称：UART1_Send_WEDS
//  功    能：按照AB A5协议发送帧数据
//  参    数：*dat      要发送的数据缓存
//            cmd       指令
//            len       dat的数据长度
///////////////////////////////////////////////////////
void UART1_Send_WEDS(void *buf, uint8_t cmd, uint16_t len)
{
    uint8_t *dat = (uint8_t *)buf;
    uint8_t buff[262] = {0};
    uint16_t num = 0;

    if (len > 254)
    {
        return; // 返回错误
    }

    buff[0] = R_STY;
    buff[1] = 0x01;
    buff[2] = len + 2;
    buff[3] = cmd;
    buff[4] = 0x01;

    for (num = 0; num < len; num++)
        buff[5 + num] = *(dat + num);

    buff[num + 5] = GetBcc(&buff[1], (len + 4));
    buff[num + 6] = GetSum(&buff[1], (len + 4));
    buff[num + 7] = R_EXT;
    len += 8;
    for (num = 0; num < len; num++)
    {
        Send(buff[num]);
    }
    return;
}
void SendBuf(uint8_t *dat, uint16_t len)
{
    uint16_t i = 0;
    for (i = 0; i < len; i++)
    {
        Send(dat[i]);
    }
}
uint8_t GetBcc(uint8_t *dat, uint8_t len)
{
    uint8_t i = 0;
    uint8_t bcc = 0;
    for (i = 0; i < len; i++)
        bcc ^= *(dat + i);
    return bcc;
}
uint8_t GetSum(uint8_t *dat, uint8_t len)
{
    uint8_t i = 0;
    uint8_t sum = 0;
    for (i = 0; i < len; i++)
        sum += *(dat + i);
    return sum;
}
/////////////////////////////////////////////////////////////////////////////
//  从UART1接收缓冲区中读取一定长度数据
// 功能：
// 从环形缓冲区中读取指定数量的数据到目标缓冲区
/////////////////////////////////////////////////////////////////////////////
uint8_t GetData_From_UARTBuff(uint8_t *buff, uint8_t no, uint8_t flag)
{
    int num;
    int tail, i;

    num = RdDataHead - RdDataTail;
    if (num < 0)
    {
        num += RDDATAMAX;
    }
    if (num < no) // 要取的数据大于缓存中数据长度
    {
        return num;
    }
    tail = RdDataTail;
    if (flag) // 缓存指针移动
    {
        tail += no;
        if (tail >= RDDATAMAX)
        {
            tail -= RDDATAMAX;
        }
        RdDataTail = tail;
        return no;
    }
    i = 0;
    while (i < no) // 取no个数据到buff
    {
        buff[i++] = CmdRdData[tail++];
        if (tail >= RDDATAMAX)
        {
            tail = 0;
        }
    }
    return num;
}
/////////////////////////////////////////////////////////////////////////////
//                 UART0 Receive WEDS frame
/////////////////////////////////////////////////////////////////////////////
uint8_t GetAFrame_From_UARTBuff(uint8_t *buf)
{
    char i = 0;
    uint8_t no = 0;
    uint8_t sum, bcc;

    do
    {
        if (GetData_From_UARTBuff(buf, 1, 0) < 1) // 判断缓存有无数据
        {
            return 0;
        }
        if (buf[0] != R_STX) // 找帧头AAH
        {
            GetData_From_UARTBuff(buf, 1, 1);
        }
        else
        {
            break;
        }
        if (i++ > 20)
        {
            return 0;
        }
    } while (1);

    if (GetData_From_UARTBuff(buf, 6, 0) < 6) // 数据小于规定长度，等待下一次循环处理
    {
        return 0;
    }

    no = buf[2] + 6;                            // 完整帧长度
    if (GetData_From_UARTBuff(buf, no, 0) < no) // 等待下一次循环处理
    {
        return 0;
    }
    if (buf[no - 1] != R_EXT) // 判断是否是帧尾
    {
        GetData_From_UARTBuff(NULL, 1, 1);
        return 0;
    }

    sum = GetSum(&buf[1], 2 + buf[2]); // sum
    if (sum != buf[no - 2])
    {
        GetData_From_UARTBuff(NULL, 1, 1);
        return (CMD_00H_VERIFY_FAULT); // 校验错误
    }

    bcc = GetBcc(&buf[1], 2 + buf[2]); // BCC
    if (bcc != buf[no - 3])
    {
        GetData_From_UARTBuff(NULL, 1, 1);
        return (CMD_00H_VERIFY_FAULT); // 校验错误
    }

    GetData_From_UARTBuff(NULL, no, 1); // 清除缓存中已被取出的数据

    return no; // 返回帧长度
}
/// @}

/// @}

/// @}
