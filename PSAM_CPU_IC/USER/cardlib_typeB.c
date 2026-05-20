/************************************************************/
// ISO 14443 TypeB 协议支持
// FM175XX 系列射频芯片
// 身份证序列号读取
/************************************************************/
#include "main.h"
#include "cardlib_fm175xx.h"

////////////////////////////////////////////////////////////////////////////////
// TypeB 全局变量
////////////////////////////////////////////////////////////////////////////////
unsigned char picc_pupi[4] = {0};         // PUPI: 防冲突物理卡号, 4字节
unsigned char TypeB_CardData[32] = {0};   // 身份证序列号数据 (8字节)
unsigned char TypeB_CardData_Len = 0;     // 卡数据长度

////////////////////////////////////////////////////////////////////////////////
// 功    能: 配置 FM175XX 为 TypeB 帧格式
// 说明    : 使用 Pcd_ConfigISOType(type=1) 的保守配置，避免信号过载
////////////////////////////////////////////////////////////////////////////////
unsigned char FM175XX_ConfigTypeB(void)
{
    /* 1. 基础控制 */
    Clear_BitMask(Status2Reg, 0x08);
    Write_Reg(ControlReg, 0x10);

    /* 2. TypeB帧格式配置 - 关键：CRC使能，106kbps */
    Write_Reg(TxModeReg, 0x83);         // TypeB帧格式, CRC使能, 106kbps
    Write_Reg(RxModeReg, 0x83);         // TypeB帧格式, CRC使能

    /* 3. 调制配置 */
    Write_Reg(TxAutoReg, 0x00);         // 关闭Force100ASK

    /* 4. 解调/接收阈值 - 使用经验证的值 */
    Write_Reg(RxThresholdReg, 0x55);    // 解调阈值（原Pcd_ConfigISOType值）

    /* 5. 射频功率配置 - 保守值，不过度增强 */
    Write_Reg(RFCfgReg, 0x68);          // 射频配置
    Write_Reg(TxBitPhaseReg, 0x87);     // TypeB位时钟相位
    Write_Reg(GsNReg, 0x83);            // 天线电导（保守值，原0xFF过大）
    Write_Reg(CWGsPReg, 0x10);          // 天线驱动（保守值，原0x3F过大）
    Write_Reg(GsNOffReg, 0x38);        // OFF电导
    Write_Reg(ModGsPReg, 0x10);         // 调制电导（保守值，原0x18过大）

    DELAY_Ms(1);
    return USER_OK;
}

////////////////////////////////////////////////////////////////////////////////
// 功    能: 恢复 FM175XX 为 TypeA 帧格式
////////////////////////////////////////////////////////////////////////////////
unsigned char FM175XX_ConfigTypeA(void)
{
    Clear_BitMask(Status2Reg, 0x08);
    Write_Reg(TxModeReg, 0x00);  // TypeA 帧格式
    Write_Reg(RxModeReg, 0x00);  // TypeA 帧格式
    return USER_OK;
}

////////////////////////////////////////////////////////////////////////////////
// 功    能: TypeB 寻卡 REQB / WUPB
// 返回值  : USER_OK 成功, USER_ERROR 无卡或错误
////////////////////////////////////////////////////////////////////////////////
unsigned char TypeB_Request(unsigned char wup, unsigned char *pAtqb, unsigned char *pAtqbLen)
{
    unsigned char status;
    unsigned char buf[8];
    unsigned char fifo_buf[32];
    unsigned int  outLen;
    unsigned char i;

    /* ★ 方案A修正1: 发送前先发 Idle 命令，确保从任何异常状态恢复 ★ */
    Write_Reg(CommandReg, 0x00);  /* Idle命令 */
    DELAY_Ms(5);

    /* 配置为 TypeB 帧格式 */
    FM175XX_ConfigTypeB();

    /* 清 FIFO 和中断标志 */
    Clear_FIFO();
    Write_Reg(ComIrqReg, 0x7F);
    Write_Reg(BitFramingReg, 0x00);

    /* 构造 REQB / WUPB 命令 */
    buf[0] = PICC_REQB;                              // 0x05
    buf[1] = 0x00;                                   // AFI = 0x00 (全应用)
    buf[2] = wup; //(wup ? REQB_PARAM_WUPB : REQB_PARAM_REQB);

    /* 设置超时: 10ms */
    Pcd_SetTimer(10);

    /* 发送并接收 */
    status = Pcd_Comm(Transceive, buf, 3, fifo_buf, &outLen);

    /* ★ 方案A修正2: REQB发送后需要等待TR0/TR1时间让卡片切换到接收状态 ★ */
    /* 根据ISO 14443-3 TypeB，TR0+TR1约1~2ms，此处通过延时给卡片足够响应时间 */
    DELAY_Ms(2);

    if (status == USER_OK)
    {
        *pAtqbLen = (unsigned char)(outLen / 8);  // 位转字节

        /* 拷贝 ATQB 数据 (从 fifo_buf[0] 开始) */
        if (*pAtqbLen >= 11)
        {
            for (i = 0; i < 11; i++)
            {
                pAtqb[i] = fifo_buf[i];
            }
            *pAtqbLen = 11;
        }
        else if (*pAtqbLen >= 4)
        {
            for (i = 0; i < *pAtqbLen; i++)
            {
                pAtqb[i] = fifo_buf[i];
            }
        }
        else
        {
            *pAtqbLen = 0;
        }
    }
    else
    {
        *pAtqbLen = 0;
    }

    return status;
}

////////////////////////////////////////////////////////////////////////////////
// 功    能: TypeB 选卡 ATTRIB
// 参数说明: pPupi[IN]  4字节 PUPI
// 返回值  : USER_OK 成功, USER_ERROR 失败
////////////////////////////////////////////////////////////////////////////////
unsigned char TypeB_Attrib(unsigned char *pPupi)
{
    unsigned char status;
    unsigned char buf[16];
    unsigned char rsp[16];
    unsigned int  outLen;

    /* 确保 TypeB 射频配置仍然有效 */
    // FM175XX_ConfigTypeB();

    /*--------------------------------------------------------------
     * ATTRIB 命令 (9 字节) - 按照PDF文档正确参数
     *   buf[0] = 0x1D      - 命令码
     *   buf[1..4] = PUPI   - 4字节物理卡号
     *   buf[5] = 0x00      - Param1: TR0/TR1=0
     *   buf[6] = 0x08      - Param2: FSDI=8 (256字节), 106kbps
     *   buf[7] = 0x01      - Param3: 不激活ISO-DEP (★关键修正★)
     *   buf[8] = 0x08      - Param4: CID=8
     *--------------------------------------------------------------*/
    buf[0] = PICC_ATTRIB_CMD;     // 0x1D
    buf[1] = pPupi[0];
    buf[2] = pPupi[1];
    buf[3] = pPupi[2];
    buf[4] = pPupi[3];
    buf[5] = 0x00;                // Param1: TR0/TR1=0
    buf[6] = 0x08;                // Param2: FSDI=8, 106kbps
    buf[7] = 0x01;                // Param3: 不激活ISO-DEP (★原值0x08会导致APDU失败★)
    buf[8] = 0x08;               // Param4: CID=8 (★原值0x00错误★)

    /* 发送前确保 FIFO 干净 */
    Clear_FIFO();
    Write_Reg(ComIrqReg, 0x7F);

    /* 设置超时: 50ms (原20ms可能不够,身份证激活需更长FWT) */
    Pcd_SetTimer(50);

    /* 发送 9 字节 ATTRIB */
    status = Pcd_Comm(Transceive, buf, 9, rsp, &outLen);

    return status;
}

////////////////////////////////////////////////////////////////////////////////
// 功    能: TypeB 发送原始数据帧并接收响应
// 参数说明: cmd[IN]     发送数据
//           cmd_len[IN] 发送长度
//           resp[OUT]   接收数据
//           resp_len[OUT] 接收长度(字节)
// 返回值  : USER_OK 成功, USER_ERROR 失败
////////////////////////////////////////////////////////////////////////////////
unsigned char Transmit_TypeB_Frame(unsigned char *cmd, unsigned char cmd_len,
                                    unsigned char *resp, unsigned char *resp_len)
{
    unsigned char status;
    unsigned int  outLen;

    /* 先发一次Idle命令，确保FM175xx从任何异常状态中恢复
     * 增加延时让芯片完全复位 */
    Write_Reg(CommandReg, 0x00);  /* Idle命令 */
    DELAY_Ms(5);

    /* 配置为 TypeB 帧格式 */
    FM175XX_ConfigTypeB();

    /* 清 FIFO 和中断标志 */
    Clear_FIFO();
    Write_Reg(ComIrqReg, 0x7F);
    Write_Reg(BitFramingReg, 0x00);

    /* 设置超时: 200ms (国标身份证激活需更长FWT) */
    Pcd_SetTimer(200);

    /* 发送数据 */
    status = Pcd_Comm(Transceive, cmd, cmd_len, resp, &outLen);

    if (status == USER_OK)
    {
        *resp_len = (unsigned char)(outLen / 8);
    }
    else
    {
        *resp_len = 0;
    }

    return status;
}

////////////////////////////////////////////////////////////////////////////////
// 功    能: TypeB 读取身份证序列号
// 流程    :
//   1. FM175XX_ConfigTypeB() + Set_Rf(3)
//   2. REQB() → ATQB / PUPI
//   3. ATTRIB() → 激活卡片 【关键步骤】
//   4. APDU: 00 36 00 00 08 → 读取芯片序列号
//   5. HALT 结束
// 返回值  : USER_OK 成功, USER_ERROR 无卡或错误
////////////////////////////////////////////////////////////////////////////////
unsigned char TypeB_CardActive(unsigned char *pPupi)
{
    unsigned char status;
    unsigned char atqb[32];
    unsigned char atqb_len;
    unsigned char i;
    unsigned char resp[32];
    unsigned char resp_len;

    TypeB_CardData_Len = 0;

    /* 1. 初始化 TypeB 模式 */
    FM175XX_ConfigTypeB();
    Set_Rf(3); // 开启射频

    /* 2. 发送 REQB, 获取 ATQB */
    for (i = 0; i < 3; i++)
    {
        status = TypeB_Request(0, atqb, &atqb_len);  // wup=1 → WUPB
        if (status == USER_OK && atqb_len >= 11)
        {
            break;
        }
        DELAY_Ms(10);
    }
    if (status != USER_OK || atqb_len < 11)
    {
        FM175XX_ConfigTypeA();
        return USER_ERROR;
    }

    /*--------------------------------------------------------------
     * 从ATQB提取PUPI
     * ATQB格式: [0]=0x50固定 | [1..4]=PUPI | [5..8]=AppData | [9..11]=ProtInfo
     *--------------------------------------------------------------*/
    pPupi[0] = atqb[1];
    pPupi[1] = atqb[2];
    pPupi[2] = atqb[3];
    pPupi[3] = atqb[4];

    /* 等待卡片切换到可接收状态 (PDF推荐5ms) */
    DELAY_Ms(5);

    /* ★ 关键修正：必须先发送 ATTRIB 激活卡片，再发送 APDU ★
     * ISO 14443-3 TypeB 要求：REQB → ATTRIB → 应用数据交换
     * 不激活就直接发送 APDU 会导致卡片不响应 */
    {
        unsigned char attrib_resp[16];
        unsigned char attrib_len;
        unsigned char attrib_status;

        /* 构造 ATTRIB 命令 */
        unsigned char attrib_buf[9];
        attrib_buf[0] = PICC_ATTRIB_CMD;  // 0x1D
        attrib_buf[1] = pPupi[0];          // PUPI byte 0
        attrib_buf[2] = pPupi[1];          // PUPI byte 1
        attrib_buf[3] = pPupi[2];          // PUPI byte 2
        attrib_buf[4] = pPupi[3];          // PUPI byte 3
        attrib_buf[5] = 0x00;              // Param1: TR0/TR1=0
        attrib_buf[6] = 0x08;              // Param2: FSDI=8 (256 bytes)
        attrib_buf[7] = 0x01;              // Param3: 不激活ISO-DEP
        attrib_buf[8] = 0x08;              // Param4: CID=8

        attrib_len = 0;
        attrib_status = Transmit_TypeB_Frame(attrib_buf, 9, attrib_resp, &attrib_len);

        if (attrib_status != USER_OK)
        {
            /* ATTRIB 失败，尝试不带CID的简化参数 */
            attrib_buf[7] = 0x00;   // Param3 = 0
            attrib_buf[8] = 0x00;   // Param4 = 0
            attrib_status = Transmit_TypeB_Frame(attrib_buf, 9, attrib_resp, &attrib_len);
        }
    }

    /* 等待 ATTRIB 完成后卡片进入激活状态 */
    DELAY_Ms(5);

    /* 3. 发送 APDU 读序列号 (在 ATTRIB 激活之后)
     * ★ PDF文档修正: APDU命令 00 36 00 00 08 (READ UID) ★
     *   00 B0 00 00 08 是 READ BINARY，属于错误命令
     */
    {
        unsigned char cmd[] = {0x00, 0x36, 0x00, 0x00, 0x08};

        resp_len = 0;
        for (i = 0; i < 32; i++) resp[i] = 0;

        status = Transmit_TypeB_Frame(cmd, 5, resp, &resp_len);

        if (status == USER_OK && resp_len >= 8)
        {
            TypeB_CardData_Len = 8;
            for (i = 0; i < 8; i++) TypeB_CardData[i] = resp[i];
        }
        else
        {
            /* fallback: 读序列号失败，返回空数据  */
            TypeB_CardData_Len = 0;
            memset(TypeB_CardData, 0, sizeof(TypeB_CardData));
        }
    }

    /* 4. HALT 卡片 */
    {
        unsigned char halt_buf[5];
        unsigned char halt_resp[4];
        unsigned char halt_len;
        halt_buf[0] = PICC_HLTB_CMD;  /* 0x50 */
        halt_buf[1] = pPupi[0];
        halt_buf[2] = pPupi[1];
        halt_buf[3] = pPupi[2];
        halt_buf[4] = pPupi[3];
        Transmit_TypeB_Frame(halt_buf, 5, halt_resp, &halt_len);
    }

    /* 恢复 TypeA 帧格式 */
    FM175XX_ConfigTypeA();

    return USER_OK;
}
