#ifndef __USER_FLASH_H
#define __USER_FLASH_H
#include "include.h"

/*
存储标志位只能每个页的前128个字节
*/

#define FLASH_PAGE_BASE ((uint32_t)0x08000000) // FLASH起始地址

#define FLASH_PCD_ADDR ((uint32_t)0x08007800)               // 读头通讯协议地址
#define FLASH_WG_TYPE ((uint32_t)(FLASH_PCD_ADDR + 4))      // WG读所有卡或只读CPU
#define FLASH_KEY_VOICED ((uint32_t)(FLASH_PCD_ADDR + 8))   // 按键提示音
#define FLASH_SET_CARD_NO ((uint32_t)(FLASH_PCD_ADDR + 12)) // 设置卡号

#define FLASH_APP_UPDATE ((uint32_t)0x08007C00) // 在线升级标志位

#define ADDWRITE_NULL 0  // 空
#define ADDWRITE_START 1 // 开始设置地址
#define ADDWRITE_END 2   // 设置地址结束

extern uint8_t R_ADD; // 485地址
extern uint8_t G_set_card_no[4]; // 设置卡号
extern uint8_t AddWriteFlag; // 设置地址标志位

extern uint32_t USER_FLASH_Read(uint32_t addr);
extern uint8_t User_FLASH_Erase_u32(uint32_t addr);
extern char USER_FLASH_Write(uint32_t addr, uint32_t data);

extern void User_Flash_Function(void);
#endif
