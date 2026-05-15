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
////////////////////////////////////////////////////////////////////////////////
unsigned char FM175XX_ConfigTypeB(void)
{
    Clear_BitMask(Status2Reg, 0x08);
    Write_Reg(ControlReg, 0x10);
    Write_Reg(TxModeReg, 0x83);         // TypeB 帧格式, CRC 开启
    Write_Reg(RxModeReg, 0x83);         // TypeB 帧格式, CRC 开启
    Write_Reg(TxAutoReg, 0x00);         // 关闭 100% ASK
    Write_Reg(RxThresholdReg, 0x55);    // 解调阈值
    Write_Reg(RFCfgReg, 0x68);          // 射频配置
    Write_Reg(TxBitPhaseReg, 0x87);      // TypeB 位时钟相位
    Write_Reg(GsNReg, 0x83);             // 天线电导
    Write_Reg(CWGsPReg, 0x10);          // 天线驱动
    Write_Reg(GsNOffReg, 0x38);          // OFF 电导
    Write_Reg(ModGsPReg, 0x10);         // 调制电导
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

    /* 配置为 TypeB 帧格式 */
    FM175XX_ConfigTypeB();

    /* 清 FIFO 和中断标志 */
    Clear_FIFO();
    Write_Reg(ComIrqReg, 0x7F);
    Write_Reg(BitFramingReg, 0x00);

    /* 构造 REQB / WUPB 命令 */
    buf[0] = PICC_REQB;                              // 0x05
    buf[1] = 0x00;                                   // AFI = 0x00 (全应用)
    buf[2] = (wup ? REQB_PARAM_WUPB : REQB_PARAM_REQB);

    /* 设置超时: 10ms */
    Pcd_SetTimer(10);

    /* 发送并接收 */
    status = Pcd_Comm(Transceive, buf, 3, fifo_buf, &outLen);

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
    FM175XX_ConfigTypeB();

    /*--------------------------------------------------------------
     * ATTRIB 命令 (9 字节)
     *   buf[0] = 0x1D      - 命令码
     *   buf[1..4] = PUPI   - 4字节物理卡号
     *   buf[5] = 0x00      - Param1
     *   buf[6] = 0x00      - Param2: FSDI=0, CID=0
     *   buf[7] = 0x00      - Param3: 不支持14443-4
     *   buf[8] = 0x00      - CID = 0
     *--------------------------------------------------------------*/
    buf[0] = PICC_ATTRIB_CMD;     // 0x1D
    buf[1] = pPupi[0];
    buf[2] = pPupi[1];
    buf[3] = pPupi[2];
    buf[4] = pPupi[3];
    buf[5] = 0x00;                // Param1
    buf[6] = 0x00;                // Param2: FSDI=0, CID=0
    buf[7] = 0x00;                // Param3
    buf[8] = 0x00;                // CID = 0

    /* 发送前确保 FIFO 干净 */
    Clear_FIFO();
    Write_Reg(ComIrqReg, 0x7F);

    /* 设置超时: 20ms */
    Pcd_SetTimer(20);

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

    /* 配置为 TypeB 帧格式 */
    FM175XX_ConfigTypeB();

    /* 清 FIFO 和中断标志 */
    Clear_FIFO();
    Write_Reg(ComIrqReg, 0x7F);
    Write_Reg(BitFramingReg, 0x00);

    /* 设置超时: 50ms */
    Pcd_SetTimer(50);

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
// 功    能: TypeB 完整寻卡 + 读取身份证序列号
// 流程    :
//   1. FM17580_Init(TypeB)
//   2. REQB() → 得到 ATQB / PUPI
//   3. ATTRIB(PUPI) → 选卡成功
//   4. Transmit_TypeB_Frame(00 B0 00 00 08) → 读取8字节序列号
//   5. 结束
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

    /* 2. 发送 REQB/WUPB, 获取 ATQB */
    for (i = 0; i < 3; i++)
    {
        status = TypeB_Request(1, atqb, &atqb_len);  // wup=1 使用 WUPB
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

    /* 提取 PUPI */
    pPupi[0] = atqb[0];
    pPupi[1] = atqb[1];
    pPupi[2] = atqb[2];
    pPupi[3] = atqb[3];

    /* 等待卡片切换 */
    DELAY_Ms(50);

    /* 3. 发送 ATTRIB 选卡 */
    status = TypeB_Attrib(pPupi);
    if (status != USER_OK)
    {
        FM175XX_ConfigTypeA();
        return USER_ERROR;
    }

    /* 等待卡片就绪 */
    DELAY_Ms(10);

    /* 4. 发送 READ SERIAL: 00 B0 00 00 08 */
    {
        unsigned char cmd[] = {0x00, 0xB0, 0x00, 0x00, 0x08};
        status = Transmit_TypeB_Frame(cmd, 5, resp, &resp_len);
    }

    /* 5. 处理响应 */
    if (status == USER_OK && resp_len >= 8)
    {
        /* 成功读取8字节序列号 */
        TypeB_CardData_Len = 8;
        for (i = 0; i < 8; i++)
        {
            TypeB_CardData[i] = resp[i];
        }
    }
    else
    {
        /* 读取失败, 使用 PUPI + Application Data 作为 fallback */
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

    /* 6. 结束 - 卡片进入休眠状态 */
    {
        unsigned char halt_buf[5];
        unsigned char halt_resp[4];
        unsigned char halt_len;
        halt_buf[0] = PICC_HLTB_CMD;    // 0x50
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
