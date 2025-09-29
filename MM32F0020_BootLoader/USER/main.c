////////////////////////////////////////////////////////////////////////////////
/// @file    main.c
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
#define _MAIN_C_

// Files includes
#include "led.h"
#include "delay.h"
#include "uart1_interrupt.h"
#include "boot.h"

////////////////////////////////////////////////////////////////////////////////
/// @addtogroup MM32_Example_Layer
/// @{

////////////////////////////////////////////////////////////////////////////////
/// @addtogroup MAIN
/// @{

////////////////////////////////////////////////////////////////////////////////
/// @addtogroup MAIN_Exported_Constants
/// @{

void Reset_Periph(void)
{
    UART_DeInit(UART1);
    NVIC_DisableIRQ(UART1_IRQn);
    NVIC_DisableIRQ(SysTick_IRQn);
//	__disable_irq();
    __set_PRIMASK(1);
}

////////////////////////////////////////////////////////////////////////////////
/// @brief  This function is main entrance.
/// @param  None.
/// @retval  0.
////////////////////////////////////////////////////////////////////////////////
int main(void)
{
    u8 flag[2];
    u16 len;

    FLASH_Read(flag, BootJumpFlagAddress, 2);   //read flag for update.

    if(strncmp((const char *)flag, (const char *)Valid_buf, 2) != 0)          //check the flag .
    {

        Reset_Periph();    //closed all IRQ and peripheral before jumpping to APP.

        __set_MSP(*(u32*)ApplicationAddress);

        ((void(*)(void))*(u32*)(0x04+ApplicationAddress))();  //  jumpping to APP.
    }

    //SysTick timer init
    DELAY_Init();

    //UART2 Init Baudrate:9600
    UART1_NVIC_Init(UART1_BAUDRATE);

    while(1)
    {
        if(gUART1_RxFlag == 1)
        {
            len = gUART1_RxCnt;
            boot_protocol(gUART1_RxBuf,len);

            gUART1_RxFlag = 0;
            gUART1_RxCnt = 0;
        }

    }

}


/// @}

/// @}

/// @}
