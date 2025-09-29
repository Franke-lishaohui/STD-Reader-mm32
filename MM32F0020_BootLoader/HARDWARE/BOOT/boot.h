#ifndef _BOOT_H_
#define _BOOT_H_

#include "sys.h"

#define ApplicationAddress  (0x8000000 + 8 * 0x400)
#define BootJumpFlagAddress (0x8000000 + 31 * 0x400)

#define APP_SIZE            (32-8) //24KB flash for app
#define Send_Size            64
#define BLOCK_NUM            4  //最多支持4段hex烧录

#define BURN_VER       "0.0.1"

#define   GET_VERSION       0x20
#define   ERASE_APP         0x21
#define   SYSTEM_RESET      0x22
#define   WRITE_APP         0x23
#define   VERIFY_APP        0x24
#define   CLEAR_FLAG        0x25
#define   WRITE_FLAG        0x26
#define   SEG_STARTADDR     0x27  //因支持hex文件多段下载，特需此指令
#define   MCU_INFO          0x28  //上位机获取MCU分给APP空间大小和APP存放的起始位置


typedef struct{
    u32 BlockStartAddr;
    u32 BlockLength;
    u32 BlockCheckSum;
}FileData_Block;    

extern const u8 Valid_buf[2];


void boot_protocol(u8* buff, u16 len);
void FLASH_Read(u8 *buff, u32 addr, u32 readNumber);


#endif




