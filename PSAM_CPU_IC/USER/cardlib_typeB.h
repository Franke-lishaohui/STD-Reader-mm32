#ifndef __TYPE_B_H
#define __TYPE_B_H

////////////////////////////////////////////////////////////////////////////////
// ISO 14443 TypeB 协议支持 (FM175XX)
// 物理卡号(PUPI)读取
////////////////////////////////////////////////////////////////////////////////

// TypeB PICC 命令字
#define PICC_REQB        0x05    // REQB/WUPB 第一字节 APf
#define PICC_HLTB_CMD    0x50    // HLTB 第一字节
#define PICC_ATTRIB_CMD  0x1D    // ATTRIB 第一字节

// REQB/WUPB Param 字节 bit3
#define REQB_PARAM_REQB  0x00    // bit3=0: REQB, 只寻空闲卡
#define REQB_PARAM_WUPB  0x08    // bit3=1: WUPB, 含休眠卡一起唤醒

// TypeB 卡片帧类型标识 (用于上报)
#define CARD_TYPE_TYPEB  0x96    // TypeB 卡片类型码

// TypeB 外部变量声明
extern unsigned char picc_pupi[4];           // TypeB PUPI (防冲突卡号, 4字节)
extern unsigned char TypeB_CardData[32];     // 身份证 APDU 读取的卡数据
extern unsigned char TypeB_CardData_Len;     // 卡数据长度 (不含 SW1 SW2)

// TypeB 驱动函数声明
extern unsigned char FM175XX_ConfigTypeB(void);      // 配置为 TypeB 帧格式
extern unsigned char FM175XX_ConfigTypeA(void);     // 恢复 TypeA 帧格式
extern unsigned char TypeB_Request(unsigned char wup, unsigned char *pAtqb, unsigned char *pAtqbLen);
extern unsigned char TypeB_Attrib(unsigned char *pAtqb, unsigned char *pPupi);
extern unsigned char TypeB_Halt(unsigned char *pPupi);
extern unsigned char TypeB_CardActive(unsigned char *pPupi);

#endif
