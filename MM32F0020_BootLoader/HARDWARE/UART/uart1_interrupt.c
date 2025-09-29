////////////////////////////////////////////////////////////////////////////////
/// @file     uart_txrx_interrupt.c
/// @author   AE TEAM
/// @brief    PWM output.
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
#define _UART_TXRX_INTERRUPT_C_

// Files includes
#include "uart1_interrupt.h"

////////////////////////////////////////////////////////////////////////////////
/// @addtogroup MM32_Example_Layer
/// @{

////////////////////////////////////////////////////////////////////////////////
/// @addtogroup MAIN
/// @{

////////////////////////////////////////////////////////////////////////////////
/// @addtogroup MAIN_Exported_Constants
/// @{

uint16_t gUART1_RxCnt = 0;

volatile uint8_t gUART1_RxFlag = 0;

u8 gUART1_RxBuf[UART1_MAX_RECV_LEN] = {0}; //接收缓冲,最大64个字节.
#if(0)
/**
*****************************************************************************************************************************************
*@Function :void UART1_GPIO_Init(void)
*@brief    :UART1 GPIO Init
*@note     :None
*@param    :None
*@retval   :None
*****************************************************************************************************************************************
*/
void UART1_GPIO_Init(void)
{
    //GPIO port set
    GPIO_InitTypeDef GPIO_InitStruct;

    RCC_AHBPeriphClockCmd(RCC_AHBENR_GPIOA, ENABLE);  
    
    //PA9 AF UART1_TX
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource9, GPIO_AF_1);
    //PA10 AF UART1_RX
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource10, GPIO_AF_1);

    //UART1_TX   GPIOA.9
    GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_9;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    //UART1_RX    GPIOA.10
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_10;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &GPIO_InitStruct);
}
#endif

/**
*****************************************************************************************************************************************
*@Function :void UART2_GPIO_Init(void)
*@brief    :UART2 GPIO Init
*@note     :None
*@param    :None
*@retval   :None
*****************************************************************************************************************************************
*/
void UART1_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    RCC_AHBPeriphClockCmd(RCC_AHBENR_GPIOA, ENABLE);
    
    //PA2 AF UART1_TX
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource12, GPIO_AF_1);
    //PA3 AF UART1_RX
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_1);

    //UART2_TX   GPIOA.12
    GPIO_StructInit(&GPIO_InitStruct);
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_12;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

    //UART2_RX    GPIOA.3
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_3;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &GPIO_InitStruct);
}

#if(0)
/**
*****************************************************************************************************************************************
*@Function :void UART1_NVIC_Init(u32 baudrate)
*@brief    :UART1 Init
*@note     :None
*@param    :baudrate：Baud rate
*@retval   :None
*****************************************************************************************************************************************
*/
void UART1_NVIC_Init(u32 baudrate)
{
    UART_InitTypeDef UART_InitStruct;
    NVIC_InitTypeDef NVIC_InitStruct;

    RCC_APB2PeriphClockCmd(RCC_APB2ENR_UART1, ENABLE);   

    //UART1 NVIC
    NVIC_InitStruct.NVIC_IRQChannel = UART1_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPriority = 1;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);

    //Baud rate
    UART_StructInit(&UART_InitStruct);
    UART_InitStruct.BaudRate = baudrate;
    //The word length is in 8-bit data format.
    UART_InitStruct.WordLength = UART_WordLength_8b;
    UART_InitStruct.StopBits = UART_StopBits_1;
    //No even check bit.
    UART_InitStruct.Parity = UART_Parity_No;
    //No hardware data flow control.
    UART_InitStruct.HWFlowControl = UART_HWFlowControl_None;
    UART_InitStruct.Mode = UART_Mode_Rx | UART_Mode_Tx;
    UART_Init(UART1, &UART_InitStruct);
    
    UART_ITConfig(UART1, UART_IER_RXIDLE|UART_IT_RXIEN, ENABLE);
    
    UART_Cmd(UART1, ENABLE);

    UART1_GPIO_Init();
}
#endif

/**
*****************************************************************************************************************************************
*@Function :void UART1_NVIC_Init(u32 baudrate)
*@brief    :UART2 Init
*@note     :None
*@param    :baudrate：Baud rate
*@retval   :None
*****************************************************************************************************************************************
*/
void UART1_NVIC_Init(u32 baudrate)
{
    UART_InitTypeDef UART_InitStruct;
    NVIC_InitTypeDef NVIC_InitStruct;

    RCC_APB1PeriphClockCmd(RCC_APB1ENR_UART1, ENABLE);

    //UART2 NVIC
    NVIC_InitStruct.NVIC_IRQChannel = UART1_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPriority = 1;
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
    
    //Baud rate
    UART_StructInit(&UART_InitStruct);
    UART_InitStruct.BaudRate = baudrate;
    //The word length is in 8-bit data format.
    UART_InitStruct.WordLength = UART_WordLength_8b;
    UART_InitStruct.StopBits = UART_StopBits_1;
    //No even check bit.
    UART_InitStruct.Parity = UART_Parity_No;
    //No hardware data flow control.
    UART_InitStruct.HWFlowControl = UART_HWFlowControl_None;
    UART_InitStruct.Mode = UART_Mode_Rx | UART_Mode_Tx;
    UART_Init(UART1, &UART_InitStruct);
    
    UART_ITConfig(UART1,UART_IT_RXIEN | UART_IER_RXIDLE, ENABLE);
    
    UART_Cmd(UART1, ENABLE);
    
    UART1_GPIO_Init();
}


/**
*****************************************************************************************************************************************
*@Function :void UART1_IRQHandler(void)
*@brief    :UART1 Interrupt Handler
*@note     :None
*@param    :None
*@retval   :None
*****************************************************************************************************************************************
*/
void UART1_IRQHandler(void)
{
    u8 recvbyte;

    // Recv packet
    if (UART_GetITStatus(UART1, UART_ISR_RX) != RESET) 
    {
        recvbyte = UART_ReceiveData(UART1);
        UART_ClearITPendingBit(UART1, UART_ISR_RX);

        if(gUART1_RxCnt < UART1_MAX_RECV_LEN)	//还可以接收数据
        {

            gUART1_RxBuf[gUART1_RxCnt++] = recvbyte;    //记录接收到的值	 
        }
        else 
        {
            gUART1_RxFlag = 1;  //强制标记接收完成
        } 
    }
    if(UART_GetITStatus(UART1, UART_ISR_RXIDLE) != RESET)
    {
        UART_ClearITPendingBit(UART1,UART_ISR_RXIDLE);
		
        gUART1_RxFlag = 1;      //标记接收完成     
    }
}


 
/**
*****************************************************************************************************************************************
*@Function :void UART_Send_Byte(UART_TypeDef* uart,u8 data)
*@brief    :UART send byte.
*@note     :None
*@param    :uart：UARTx,dat：(A byte data).
*@retval   :None
*****************************************************************************************************************************************
*/
void UART_Send_Byte(UART_TypeDef* uart,u8 data)
{
    UART_SendData(uart, data);
    while(!UART_GetFlagStatus(uart, UART_FLAG_TXEPT));
}

/**
*****************************************************************************************************************************************
*@Function :void UART_Send_Group(UART_TypeDef* uart,u8* buf, u16 len)
*@brief    :UART send bytes.
*@note     :None
*@param    :uart：UARTx,buf:buffer address,len:data length.
*@retval   :None
*****************************************************************************************************************************************
*/
void UART_Send_Group(UART_TypeDef* uart,u8* buf, u16 len)
{
    while(len--)
    {
       UART_Send_Byte(uart,*buf++);
    }
}

/**
*****************************************************************************************************************************************
*@Function :void UART_SendString(UART_TypeDef* uart,s8* str)
*@brief    :UART send string.
*@note     :None
*@param    :uart：UARTx,str:string address.
*@retval   :None
*****************************************************************************************************************************************
*/
void UART_SendString(UART_TypeDef* uart,s8* str)
{
    while(*str)
    {
        UART_Send_Byte(uart,*str++);
    }
}




/// @}


/// @}

/// @}

