#ifndef CPU_CARD_H
#define CPU_CARD_H

struct ATS_STR
{
    unsigned char TL;
    unsigned char T0;
    unsigned char TA1;
    unsigned char TB1;
    unsigned char TC1;
    unsigned char FSCI; // FSCI=T0&0x0F
    unsigned char FWI;  // FWI=(TB1&0xF0)>>4;
    unsigned char SFGI; // SFGI=T0&0x0F
};

struct CPU_CARD_STR
{
    unsigned char PCB;
    unsigned char CID;
    unsigned char WTXM;
    unsigned char FSD;
    unsigned int FWT;
    struct ATS_STR ATS;
};

extern struct CPU_CARD_STR CPU_CARD_data;

extern void CPU_CARD_PCB_CONVER(void);
extern unsigned char CPU_CARD_BaudRate_Set(unsigned char mode);
extern unsigned char CPU_CARD_TPDU(unsigned char send_len, unsigned char *send_buff, unsigned char *rece_len, unsigned char *rece_buff);
extern unsigned char CPU_CARD_Rats(unsigned char Crad_Pcb, unsigned char Fsdi_Cid, unsigned char *rece_len, unsigned char *rece_buff);
extern unsigned char CPU_CARD_PPS(unsigned char pps0, unsigned char pps1, unsigned char *rece_len, unsigned char *rece_buff);
extern unsigned char CPU_CARD_I_Block(unsigned char send_len, unsigned char *send_buff, unsigned char *rece_len, unsigned char *rece_buff);
extern unsigned char CPU_CARD_R_Block(unsigned char *rece_len, unsigned char *rece_buff);
extern unsigned char CPU_CARD_WTX(unsigned char wtxm, unsigned char *rece_len, unsigned char *rece_buff);
extern unsigned char CPU_CARD_Deselect(void);
extern unsigned char CPU_CARD_FSD(unsigned char fsdi);
extern unsigned int CPU_CARD_FWT(unsigned char fwi);
extern unsigned char CPU_CARD_NAK(unsigned char *rece_len, unsigned char *rece_buff);
extern unsigned char CPU_CARD_ACK(unsigned char *rece_len, unsigned char *rece_buff);
#endif
