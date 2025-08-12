#include "User_IAP.h"
#include "User_FLASH.h"
#include "User_Uart.h"
#include "include.h"
#define App_Update 0x12345678 // 第一个应用程序起始地址(存放在FLASH)  8K的空间

typedef void (*iapfun)(void); // 定义一个函数类型的参数

__asm void WFI_SET(void)
{
	WFI;
}
// 关闭所有中断
__asm void INTX_DISABLE(void)
{
	CPSID I;
}
// 开启所有中断
__asm void INTX_ENABLE(void)
{
	CPSIE I;
}
// 设置栈顶地址
// addr:栈顶地址uint8_t
__asm void MSR_MSP(uint32_t addr)
{
	MSR MSP, r0 // set Main Stack value
				 BX r14
}
void IAP_SoftReset(void)
{
	if (USER_FLASH_Write(FLASH_APP_UPDATE, App_Update) == USER_OK)
	{
		NVIC_SystemReset();
	}
}
