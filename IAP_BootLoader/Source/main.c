/*!
 * @file        main.c
 * @brief       Main program body
 * @version     V1.0.0
 * @date        2022-09-20
 * @attention
 *
 *  Copyright (C) 2022 Geehy Semiconductor
 *  You may not use this file except in compliance with the
 *  GEEHY COPYRIGHT NOTICE (GEEHY SOFTWARE PACKAGE LICENSE).
 *  The program is only for reference, which is distributed in the hope
 *  that it will be useful and instructional for customers to develop
 *  their software. Unless required by applicable law or agreed to in
 *  writing, the program is distributed on an "AS IS" BASIS, WITHOUT
 *  ANY WARRANTY OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the GEEHY SOFTWARE PACKAGE LICENSE for the governing permissions
 *  and limitations under the License.
 */

/* Includes */
#include "main.h"
#include <stdio.h>
#include <string.h>
// 支持将向量表转移到SRAM
/**********************************function*******************************/
#define VECTOR_SIZE (0xC0) // 48个中断向量（每个占4字节）
#define APPLICATION_ADDRESS (uint32_t)(0x08000000) // APP START ADDRESS

uint32_t JumpAddress;
pFunction Jump_To_Application;
volatile uint32_t tick = 0;
extern uint32_t SystemCoreClock;
/*!
 * @brief       Main program
 * @param       None
 * @retval      None
 */
int main(void)
{
	uint16_t s_sign = 0;

    // 把48个中断向量拷贝到SRAM中，每个中断占4字节
    memcpy((void *)0x20000000, (void *)APPLICATION_ADDRESS, VECTOR_SIZE);
    // Enable the SYSCFG Peripheral Clock
    RCC_APB1PeriphClockCmd(RCC_APB1RSTR_SYSCFG, ENABLE);
    // Remap SRAM at 0x00000000 将SRAM中的向量表映射到0x0000000
    SYSCFG_MemoryRemapConfig(SYSCFG_MemoryRemap_SRAM);

	/* 判断是否是升级模式 */
	s_sign = (*(uint16_t *)UPDATE_FLAG_ADDRESS) & 0xFFFF;
	if (s_sign == 0xA55A)
	{
        /* 初始化串口 */
        USART_Init(DEBUG_USART_BAUDRATE);

        /* 配置Flash可写 */
        FLASH_IAP_Init();		// 升级模式
		while (1)
		{
			/* 下载升级文件 */
			Download();
		}
	}
	else
	{
		/* 跳转到应用 */
		Jump_to_App();
	}
}

/*!
 * @brief       Delay
 * @param       None
 * @retval      None
 */
void Delay(void)
{
	tick = 0;
	while (tick < 500)
		;
}

/*!
 * @brief       Delay
 * @param       None
 * @retval      None
 */
void Delay_Ex(uint32_t count)
{
	tick = 0;
	while (tick < count)
		;
}


void Reset_Periph(void)
{
    UART_DeInit(UART1);
    NVIC_DisableIRQ(UART1_IRQn);
    NVIC_DisableIRQ(SysTick_IRQn);
	// __disable_irq();
    __set_PRIMASK(1);
}

/*!
 * @brief       跳转到用户应用程序
 * @details     此函数负责从 BootLoader 跳转到用户应用程序。
 *              它会执行以下操作：
 *              1. 检查用户应用程序的复位向量是否合法。
 *              2. 复制用户应用程序的中断向量表到 RAM。
 *              3. 配置系统寄存器以支持跳转。
 *              4. 设置主堆栈指针 (MSP)。
 *              5. 跳转到用户应用程序的复位地址。
 * @retval      None
 */

void Jump_to_App(void)
{
    Reset_Periph();    //closed all IRQ and peripheral before jumpping to APP.

    __set_MSP(*(u32*)USER_APP1_START_ADDRESS);

    ((void(*)(void))*(u32*)(0x04 + USER_APP1_START_ADDRESS))();  //  jumpping to APP.
    return;
}
