#ifndef __USER_FLASH_H
#define __USER_FLASH_H
#include "include.h"

/*
存储标志位只能每个页的前128个字节
*/
#define FLASH_PAGE_BASE ((uint32_t)0x08000000)   // FLASH起始地址
#define FLASH_READER_MODE ((uint32_t)0x08007800) // 读所有卡或只读CPU
#define FLASH_APP_UPDATE ((uint32_t)0x08007C00)  // 在线升级标志位

extern char G_Reader_Mode; // 读卡模式
extern uint32_t USER_FLASH_Read(uint32_t addr);
extern uint8_t User_FLASH_Erase_u32(uint32_t addr);
extern char USER_FLASH_Write(uint32_t addr, uint32_t data);
extern void User_Flash_Function(void);
#endif
