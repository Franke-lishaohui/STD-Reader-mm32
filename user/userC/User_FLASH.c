#include "User_Flash.h"
#include "User_Gpio.h"
#include <stdlib.h>

uint8_t AddWriteFlag = 0;
uint8_t G_set_card_no[4] = {0xFF, 0xFF, 0xFF, 0xFF}; // 设置卡号

/*****************************************************************************************
**  函数名称：	USER_FLASH_Read
**  函数作用：	读取FLASH地址内的值
**  入口参数：	addr：地址
**  返回值：		返回数据
******************************************************************************************/
uint32_t USER_FLASH_Read(uint32_t addr)
{
	return *(__IO uint32_t *)addr;
}
/*****************************************************************************************
**  函数名称：	USER_FLASH_Write
**  函数作用：	向指定FLASH地址内写入（u32）数据
**  入口参数：	addr:FLASH地址
**					  data：需要写入的数据
**  返回值：		USER_OK，USER_ERROR
******************************************************************************************/
char USER_FLASH_Write(uint32_t addr, uint32_t data)
{

	if (USER_FLASH_Read(addr) == data)
		return USER_OK;

	//
	if (User_FLASH_Erase_u32(addr) == USER_ERROR) // 擦除这个扇区
	{
		return USER_ERROR;
	}
	FLASH_Unlock();
	FLASH_ProgramWord(addr, data);
	FLASH_Lock();
	if (USER_FLASH_Read(addr) == data)
		return USER_OK;
	else
		return USER_ERROR;
}
/*****************************************************************************************
**  函数名称：User_FLASH_Erase_u32
**  函数作用：清除某一标志位（u32）型
**  入口参数：标志位地址
**  返回值：		OK,ERROR
******************************************************************************************/
uint8_t User_FLASH_Erase_u32(uint32_t addr)
{
	//	uint8_t buff[128];
	uint8_t *buff = (uint8_t *)(malloc(/*sizeof(uint8_t) **/ 128));
	uint16_t i;
	uint32_t data, page_head;
	data = *(uint32_t *)(addr);
	if (data != 0xffffffff)
	{
		page_head = addr - FLASH_PAGE_BASE;
		page_head = page_head / 1024;
		page_head *= 1024;
		page_head += FLASH_PAGE_BASE;

		for (i = 0; i < 128; i += 4)
		{
			data = *(uint32_t *)(page_head + i);
			buff[0 + i] = (uint8_t)(data >> 24);
			buff[1 + i] = (uint8_t)(data >> 16);
			buff[2 + i] = (uint8_t)(data >> 8);
			buff[3 + i] = (uint8_t)(data);
		}
		FLASH_Unlock(); //	FLASH解锁

		//	FLASH_ClearFlag(FLASH_FLAG_BSY|FLASH_FLAG_EOP|FLASH_FLAG_PGERR|FLASH_FLAG_WRPERR);
		FLASH_ErasePage(addr); // 擦除

		for (i = 0; i < 128; i += 4)
		{
			data = buff[0 + i];
			data = (data << 8) | buff[1 + i];
			data = (data << 8) | buff[2 + i];
			data = (data << 8) | buff[3 + i];
			if (data != 0xffffffff && page_head + i != addr)
			{
				FLASH_ProgramWord(page_head + i, data); // 写入
			}
		}
		//		FLASH_ClearFlag(FLASH_FLAG_BSY|FLASH_FLAG_EOP|FLASH_FLAG_PGERR|FLASH_FLAG_WRPERR);
		FLASH_Lock();				//	FLASH上锁
		data = *(uint32_t *)(addr); // 修改地址后重新获取地址
		free(buff);
		if (data == 0xffffffff) // 清除成功
			return USER_OK;
		else
			return USER_ERROR;
	}
	else
	{
		free(buff);
		return USER_OK;
	}
}

/*****************************************************************************************
**  函数名称：	User_Flash_Function
**  函数作用：	根据FLASH内容设置参数
**  入口参数：	无
**  返回值：		无
******************************************************************************************/

void User_Flash_Function(void)
{
//#if ONLY_CPU
//	/*设置WG读卡模式*/
//	if (USER_FLASH_Read(FLASH_WG_TYPE) != 0xffffffff)
//	{
//		WG_OUT_type = USER_FLASH_Read(FLASH_WG_TYPE);
//	}
//	else
//	{
//		WG_OUT_type = WG_OUT_CPU; // 此处修改
//		USER_FLASH_Write(FLASH_WG_TYPE, WG_OUT_type);
//	}
//#else
//	/*设置WG读卡模式*/
//	if (USER_FLASH_Read(FLASH_WG_TYPE) != 0xffffffff)
//	{
//		WG_OUT_type = USER_FLASH_Read(FLASH_WG_TYPE);
//	}
//	else
//	{
//		WG_OUT_type = WG_OUT_ALL;
//		USER_FLASH_Write(FLASH_WG_TYPE, WG_OUT_type);
//	}
//#endif
	
	/*按键提示音*/
	if (USER_FLASH_Read(FLASH_KEY_VOICED) != 0xFFFFFFFF)
	{
		KEY_VOICED = USER_FLASH_Read(FLASH_KEY_VOICED);
	}
	else
	{
		KEY_VOICED = TIPS_KEY_VOICED;
		USER_FLASH_Write(FLASH_KEY_VOICED, KEY_VOICED);
	}
}
