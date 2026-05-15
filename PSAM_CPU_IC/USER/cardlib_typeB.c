/************************************************************/
// ISO 14443 TypeB 协议支持
// FM175XX 系列射频芯片
// 物理卡号(PUPI)读取
/************************************************************/
#include "main.h"
#include "cardlib_fm175xx.h"

////////////////////////////////////////////////////////////////////////////////
// TypeB 全局变量
////////////////////////////////////////////////////////////////////////////////
unsigned char picc_pupi[4] = {0};         // PUPI: 防冲突物理卡号, 4字节
unsigned char TypeB_CardData[32] = {0};   // 身份证 APDU 读取的卡数据
unsigned char TypeB_CardData_Len = 0;     // 卡数据长度 (不含 SW1 SW2)

////////////////////////////////////////////////////////////////////////////////
// 功    能: 配置 FM175XX 为 TypeB 帧格式 (参照 FM17550_B.c 的 Pcd_ConfigISOType)
// 说    明: 与 Pcd_ConfigISOType(1) 基本一致，确保与 MF17550 行为对齐
////////////////////////////////////////////////////////////////////////////////
unsigned char FM175XX_ConfigTypeB(void)
{
    Clear_BitMask(Status2Reg, 0x08);
    Write_Reg(ControlReg, 0x10);
    Write_Reg(TxModeReg, 0x83);         // TypeB 帧格式, CRC 开启
    Write_Reg(RxModeReg, 0x83);         // TypeB 帧格式, CRC 开启
    Write_Reg(TxAutoReg, 0x00);         // 关闭 100% ASK
    Write_Reg(RxThresholdReg, 0x55);    // 解调阈值 (与 FM17550 一致)
    Write_Reg(RFCfgReg, 0x68);         // 射频配置
    Write_Reg(TxBitPhaseReg, 0x87);     // TypeB 位时钟相位
    Write_Reg(GsNReg, 0x83);            // 天线电导
    Write_Reg(CWGsPReg, 0x10);         // 天线驱动
    Write_Reg(GsNOffReg, 0x38);        // OFF 电导
    Write_Reg(ModGsPReg, 0x10);        // 调制电导
    DELAY_Ms(1);                        // 参照 Pcd_ConfigISOType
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
// 参数说明: wup[IN]       0 = REQB(只寻空闲卡)  1 = WUPB(含休眠卡)
//           pAtqb[OUT]   接收到的 ATQB, 最多 12 字节
//           pAtqbLen[OUT] 实际接收字节数
// 返回值  : USER_OK 成功, USER_ERROR 无卡或错误
// 协议参考: ISO 14443-3 TypeB
//   REQB 帧 = 0x05 | AFI(0x00) | Param(0x00)  共3字节, 自动加CRC_B
//   WUPB 帧 = 0x05 | AFI(0x00) | Param(0x08)  共3字节 (参照 FM17550_B.c)
// 注意: 身份证读卡器使用 WUPB (wup=1) 来唤醒休眠卡
////////////////////////////////////////////////////////////////////////////////
unsigned char TypeB_Request(unsigned char wup, unsigned char *pAtqb, unsigned char *pAtqbLen)
{
    unsigned char status;
    unsigned char buf[8];
    unsigned char fifo_buf[32];       /* FIFO 接收缓冲区，加大到 32 防止越界 */
    unsigned int  outLen;
    unsigned char i;

    /* 配置为 TypeB 帧格式 */
    FM175XX_ConfigTypeB();

    /* 清 FIFO 和中断标志 */
    Clear_FIFO();
    Write_Reg(ComIrqReg, 0x7F);
    Write_Reg(BitFramingReg, 0x00);

    /* 构造 REQB / WUPB 命令 (参照 FM17550_B.c TypeB_WUP/TypeB_Request) */
    buf[0] = PICC_REQB;                              // APf = 0x05
    buf[1] = 0x00;                                   // AFI = 0x00 (全应用)
    buf[2] = (wup ? REQB_PARAM_WUPB : REQB_PARAM_REQB); // WUPB=0x08 / REQB=0x00

    /* 设置超时: 10ms (参照 FM17550_B.c Pcd_SetTimer(10)) */
    Pcd_SetTimer(10);

    /* 发送并接收 —— 使用 fifo_buf 防止缓冲区越界 */
    status = Pcd_Comm(Transceive, buf, 3, fifo_buf, &outLen);

    if (status == USER_OK)
    {
        *pAtqbLen = (unsigned char)(outLen / 8);  // 位转字节

        /*--------------------------------------------------------------
         * FM175XX/NFC 芯片返回格式 (CRC 已由硬件自动剥离):
         *   fifo_buf[0]    = 0x50  (ATQB 标识字节, 必须跳过)
         *   fifo_buf[1..4] = PUPI (4字节物理卡号)
         *   fifo_buf[5..8] = Application Data (4字节)
         *   fifo_buf[9..11]= Protocol Info (3字节)
         * 共12字节: 0x50(1) + ATQB有效数据(11) = 12
         *--------------------------------------------------------------*/

        /* 检查是否有足够数据 (ATQB 12字节: 无 0x50 标识, 直接是 PUPI+应用数据+协议信息) */
        if (*pAtqbLen >= 11)
        {
            /* FM175XX 返回的 ATQB 无 0x50 标识, 直接从 PUPI 开始 */
            for (i = 0; i < 11; i++)
            {
                pAtqb[i] = fifo_buf[i];   /* fifo_buf[0..10] → pAtqb[0..10] */
            }
            *pAtqbLen = 11;           /* ATQB 有效数据 11 字节 */
        }
        /* 兜底: 数据不足时直接拷贝可用数据 */
        else if (*pAtqbLen >= 4)
        {
            /* 至少有 PUPI(4) 字节 */
            for (i = 0; i < *pAtqbLen; i++)
            {
                pAtqb[i] = fifo_buf[i];
            }
        }
        else
        {
            /* 数据太少, 无法解析 */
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
// 功    能: TypeB 选卡 ATTRIB, 提取 PUPI (物理卡号)
// 参数说明: pAtqb[IN]  WUPB 返回的 ATQB (11字节, 已跳过0x50标识, PUPI开始)
//           pPupi[OUT] 提取的 4 字节 PUPI (物理卡号)
// 返回值  : USER_OK 成功, USER_ERROR 失败
// 说    明: PUPI = ATQB[0..3] (ATQB 前4字节)
//   ATTRIB 帧 (参照 FM17550_B.c TypeB_Select):
//     = 0x1D | PUPI(4) | Param1(0x00) | Param2(0x08) | Param3(0x01) | CID(0x00)
//   共 9 字节 (固定, 不检测 CID 支持)
// 注意: 二代身份证 ATTRIB 响应为 S(ACK) = 0x50 (1字节)
////////////////////////////////////////////////////////////////////////////////
unsigned char TypeB_Attrib(unsigned char *pAtqb, unsigned char *pPupi)
{
    unsigned char status;
    unsigned char buf[16];
    unsigned char rsp[16];
    unsigned int  outLen;

    unsigned int i;
    /* 确保 TypeB 射频配置仍然有效 */
    FM175XX_ConfigTypeB();

    /* PUPI: ATQB 前4字节 */
    pPupi[0] = pAtqb[0];
    pPupi[1] = pAtqb[1];
    pPupi[2] = pAtqb[2];
    pPupi[3] = pAtqb[3];

    /*--------------------------------------------------------------
     * ATTRIB 命令 (9 字节, 已验证可工作)
     *   buf[0] = 0x1D      - 命令码
     *   buf[1..4] = PUPI   - 4字节物理卡号
     *   buf[5] = 0x00      - Param1
     *   buf[6] = 0x08      - Param2: FSDI=0, CID_enable=1
     *   buf[7] = 0x01      - Param3: 14443-4 compatible
     *   buf[8] = 0x00      - CID = 0
     *--------------------------------------------------------------*/
    buf[0] = PICC_ATTRIB_CMD;     // 0x1D
    buf[1] = pPupi[0];
    buf[2] = pPupi[1];
    buf[3] = pPupi[2];
    buf[4] = pPupi[3];
    buf[5] = 0x00;                // Param1
    buf[6] = 0x00;                // Param2: FSDI=0, CID=0
    buf[7] = 0x00;                // Param3: 不支持14443-4
    buf[8] = 0x00;                // CID = 0

    /* 诊断: 打印 ATTRIB 命令内容 */
    Send(0xBB);
    for (i = 0; i < 9; i++)
        Send(buf[i]);

    /* 发送前确保 FIFO 干净 */
    Clear_FIFO();
    Write_Reg(ComIrqReg, 0x7F);

    /* 诊断: FIFO 状态 */
    Send(0xBF);
    Send(Read_Reg(FIFOLevelReg));
    Send(Read_Reg(ErrorReg));

    /* 设置超时: 20ms */
    Pcd_SetTimer(20);

    /* 发送 9 字节 ATTRIB */
    status = Pcd_Comm(Transceive, buf, 9, rsp, &outLen);

    /* 诊断: 打印 ATTRIB 响应 */
    Send(0xEE);
    Send(status);
    Send((unsigned char)(outLen / 8));
    for (i = 0; i < 8 && i < (outLen / 8); i++)
        Send(rsp[i]);

    return status;
}

////////////////////////////////////////////////////////////////////////////////
// 功    能: TypeB 令卡片进入休眠状态 HLTB (参照 FM17550_B.c TypeB_Halt)
// 参数说明: pPupi[IN] 4字节 PUPI
// 返回值  : USER_OK 成功, USER_ERROR 失败
// 说明    : HLTB 命令 = 0x50 | PUPI(4) = 5字节
//           卡片响应 S(ACK) = 0x50
////////////////////////////////////////////////////////////////////////////////
unsigned char TypeB_Halt(unsigned char *pPupi)
{
    unsigned char status;
    unsigned char buf[8];
    unsigned char rsp[4];
    unsigned int  outLen;

    /* 清 FIFO 和中断标志 */
    Clear_FIFO();
    Write_Reg(ComIrqReg, 0x7F);

    /* HLTB 命令 (参照 FM17550_B.c) */
    buf[0] = PICC_HLTB_CMD;    // 0x50
    buf[1] = pPupi[0];
    buf[2] = pPupi[1];
    buf[3] = pPupi[2];
    buf[4] = pPupi[3];

    /* 设置超时: 10ms (参照 FM17550_B.c Pcd_SetTimer(10)) */
    Pcd_SetTimer(10);

    status = Pcd_Comm(Transceive, buf, 5, rsp, &outLen);

    return status;
}

////////////////////////////////////////////////////////////////////////////////
// 功    能: TypeB 发送原始 APDU 并接收响应 (无 PCB/CID 封装)
// 参数说明: cmd[IN]     APDU 命令数据
//           cmd_len[IN] 命令长度
//           resp[OUT]   响应数据 (含 SW1 SW2)
//           resp_len[OUT] 响应长度 (字节)
// 返回值  : USER_OK 成功, USER_ERROR 失败
// 说    明: 身份证 ATTRIB 后未正确进入 14443-4 模式,
//           需要直接发送 APDU, 不加 PCB/CID/NAD 封装
////////////////////////////////////////////////////////////////////////////////
unsigned char TypeB_APDU(const unsigned char *cmd, unsigned char cmd_len,
                         unsigned char *resp, unsigned char *resp_len)
{
    unsigned char status;
    unsigned char buf[64];
    unsigned int  outLen;
    unsigned char retry;

    *resp_len = 0;

    for (retry = 0; retry < 3; retry++)
    {
        Feed_IDOG();
        FM175XX_ConfigTypeB();

        Clear_FIFO();
        Write_Reg(ComIrqReg, 0x7F);
        Write_Reg(BitFramingReg, 0x00);

        /* 拷贝 APDU 到发送缓冲区 */
        memcpy(buf, cmd, cmd_len);

        Pcd_SetTimer(100);  /* 身份证响应慢, 100ms 超时 */

        status = Pcd_Comm(Transceive, buf, cmd_len, resp, &outLen);

        if (status == USER_OK && outLen >= 8)
        {
            *resp_len = (unsigned char)(outLen / 8);
            break;
        }

        DELAY_Ms(10);
    }

    return status;
}

////////////////////////////////////////////////////////////////////////////////
// 功    能: TypeB 完整寻卡 + 读取身份证物理号
// 参数说明: pPupi[OUT] 4字节 PUPI (防冲突卡号)
// 返回值  : USER_OK 成功, USER_ERROR 无卡或错误
// 流程    : WUPB -> ATQB -> ATTRIB -> APDU(选应用+读物理号) -> HLTB -> 恢复TypeA
// 说    明: 身份证物理号存储在 TypeB_CardData[], 长度在 TypeB_CardData_Len
////////////////////////////////////////////////////////////////////////////////
unsigned char TypeB_CardActive(unsigned char *pPupi)
{
    unsigned char status;
    unsigned char atqb[32];
    unsigned char atqb_len;
    unsigned char i;
    unsigned char resp[64];
    unsigned char resp_len;

    TypeB_CardData_Len = 0;

    Set_Rf(3); // turn on radio
    Pcd_SetTimer(1);

    /* 1. 发送 WUPB (唤醒含休眠的卡), 获取 ATQB */
    for (i = 0; i < 3; i++)
    {
        status = TypeB_Request(1, atqb, &atqb_len);
        if (status == USER_OK && atqb_len >= 11)
        {
            break;
        }
    }
    if (status != USER_OK || atqb_len < 11)
    {
        FM175XX_ConfigTypeA();
        return USER_ERROR;
    }

    /* 诊断: WUPB ATQB 响应 */
    Send(0xAA);
    Send(status);
    Send(atqb_len);
    for (i = 0; i < atqb_len && i < 16; i++)
        Send(atqb[i]);

    /* 提取 PUPI 到 pPupi */
    for (i = 0; i < 4; i++)
        pPupi[i] = atqb[i];

    /* 2. WUPB 完成后给卡片留足切换时间 */
    DELAY_Ms(100);

    /* 3. 发送 ATTRIB 选卡 */
    status = TypeB_Attrib(atqb, pPupi);
    Send(0xCC);
    Send(status);
    Send(0xDD);
    Send(pPupi[0]);
    Send(pPupi[1]);
    Send(pPupi[2]);
    Send(pPupi[3]);
    if (status != USER_OK)
    {
        FM175XX_ConfigTypeA();
        return USER_ERROR;
    }

    /* ATTRIB 后等待卡片就绪 */
    DELAY_Ms(10);
    Feed_IDOG();

    /*--------------------------------------------------------------
     * 4. READ SERIAL: 00 B0 00 00 08 (读取8字节芯片序列号)
     *--------------------------------------------------------------*/
    {
        unsigned char cmd[] = {0x00, 0xB0, 0x00, 0x00, 0x08};
        Feed_IDOG();
        status = TypeB_APDU(cmd, sizeof(cmd), resp, &resp_len);
        Feed_IDOG();
    }
    Send(0xD6);
    Send(status);
    Send(resp_len);
    if (resp_len > 0) { for (i = 0; i < resp_len && i < 16; i++) Send(resp[i]); }

apdu_success:

    if (status == USER_OK && resp_len > 2 &&
        resp[resp_len-2] == 0x90 && resp[resp_len-1] == 0x00)
    {
        TypeB_CardData_Len = resp_len - 2;
        if (TypeB_CardData_Len > sizeof(TypeB_CardData))
            TypeB_CardData_Len = sizeof(TypeB_CardData);
        memcpy(TypeB_CardData, resp, TypeB_CardData_Len);

        for (i = 0; i < 4 && i < TypeB_CardData_Len; i++)
            pPupi[i] = TypeB_CardData[i];
    }
    else
    {
        /* APDU 失败时，使用 PUPI + Application Data 作为卡号 (共8字节) */
        TypeB_CardData_Len = 8;
        TypeB_CardData[0] = atqb[0];  /* PUPI[0] */
        TypeB_CardData[1] = atqb[1];  /* PUPI[1] */
        TypeB_CardData[2] = atqb[2];  /* PUPI[2] */
        TypeB_CardData[3] = atqb[3];  /* PUPI[3] */
        TypeB_CardData[4] = atqb[4];  /* AppData[0] */
        TypeB_CardData[5] = atqb[5];  /* AppData[1] */
        TypeB_CardData[6] = atqb[6];  /* AppData[2] */
        TypeB_CardData[7] = atqb[7];  /* AppData[3] */
    }

    /* 5. 令卡片进入休眠 */
    TypeB_Halt(pPupi);

    /* 6. 恢复 TypeA 帧格式 */
    FM175XX_ConfigTypeA();

    return USER_OK;
}
