/*!
 * @file        bsp_usart.c
 * @brief       Usart board support package body
 * @version     V1.0.0
 * @date        2022-09-20
 * @attention
 *
 *  Copyright (C) 2022 Geehy Semiconductor
 *
 *  You may not use this file except in compliance with the
 *  GEEHY COPYRIGHT NOTICE (GEEHY SOFTWARE PACKAGE LICENSE).
 *
 *  The program is only for reference, which is distributed in the hope
 *  that it will be useful and instructional for customers to develop
 *  their software. Unless required by applicable law or agreed to in
 *  writing, the program is distributed on an "AS IS" BASIS, WITHOUT
 *  ANY WARRANTY OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the GEEHY SOFTWARE PACKAGE LICENSE for the governing permissions
 *  and limitations under the License.
 */

/* Includes */
#include "bsp_usart.h"
#include <stdio.h>

/** @defgroup BSP_USART_Functions Functions
  @{
  */

#if defined(__CC_ARM) || defined(__ICCARM__) || (defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050))

/*!
 * @brief       Redirect C Library function printf to serial port.
 *              After Redirection, you can use printf function.
 * @param       ch:  The characters that need to be send.
 * @param       *f:  pointer to a FILE that can recording all information
 *              needed to control a stream
 * @retval      The characters that need to be send.
 * @note
 */
int fputc(int ch, FILE *f)
{
    /* send a byte of data to the serial port */
    UART_SendData(DEBUG_USART, (uint8_t)ch);

    /* wait for the data to be send  */
    while (UART_GetFlagStatus(DEBUG_USART, UART_FLAG_TXEMPTY) == RESET)
        ;

    return (ch);
}

#elif defined(__GNUC__)

/*!
 * @brief       Redirect C Library function printf to serial port.
 *              After Redirection, you can use printf function.
 * @param       ch:  The characters that need to be send.
 * @retval      The characters that need to be send.
 * @note
 */
int __io_putchar(int ch)
{
    /* send a byte of data to the serial port */
    UART_SendData(DEBUG_USART, ch);

    /* wait for the data to be send  */
    while (UART_GetFlagStatus(DEBUG_USART, UART_FLAG_TXEMPTY) == RESET)
        ;

    return ch;
}

/*!
 * @brief       Redirect C Library function printf to serial port.
 *              After Redirection, you can use printf function.
 * @param       file:  Meaningless in this function.
 * @param       *ptr:  Buffer pointer for data to be sent.
 * @param       len:  Length of data to be sent.
 * @retval      The characters that need to be send.
 * @note
 */
int _write(int file, char *ptr, int len)
{
    int i;
    for (i = 0; i < len; i++)
    {
        __io_putchar(*ptr++);
    }

    return len;
}

#else
#warning Not supported compiler type
#endif

/*!
 * @brief       USART Init
 * @param       baudRate
 * @retval      None
 * @note
 */
void USART_Init(uint32_t baudRate)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    UART_InitTypeDef UART_InitStructure;

    RCC_APB1PeriphClockCmd(RCC_APB1ENR_UART1, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBENR_GPIOA, ENABLE);

    GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_1);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource12, GPIO_AF_1);

    UART_StructInit(&UART_InitStructure);
    UART_InitStructure.UART_BaudRate = baudRate;
    UART_InitStructure.UART_WordLength = UART_WordLength_8b;
    UART_InitStructure.UART_StopBits = UART_StopBits_1;
    UART_InitStructure.UART_Parity = UART_Parity_No;
    UART_InitStructure.UART_HardwareFlowControl = UART_HardwareFlowControl_None;
    UART_InitStructure.UART_Mode = UART_GCR_TX | UART_GCR_RX;
    UART_Init(UART1, &UART_InitStructure);

    UART_ITConfig(UART1, UART_IT_RXIEN, ENABLE);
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
