////////////////////////////////////////////////////////////////////////////////
/// @file     tim1_pwm_shift.c
/// @author   AE TEAM
/// @brief    PWM output.
////////////////////////////////////////////////////////////////////////////////
/// @attention
///
/// THE EXISTING FIRMWARE IS ONLY FOR REFERENCE, WHICH IS DESIGNED TO PROVIDE
/// CUSTOMERS WITH CODING INFORMATION ABOUT THEIR PRODUCTS SO THEY CAN SAVE
/// TIME. THEREFORE, MINDMOTION SHALL NOT BE LIABLE FOR ANY DIRECT, INDIRECT OR
/// CONSEQUENTIAL DAMAGES ABOUT ANY CLAIMS ARISING OUT OF THE CONTENT OF SUCH
/// HARDWARE AND/OR THE USE OF THE CODING INFORMATION CONTAINED HEREIN IN
/// CONNECTION WITH PRODUCTS MADE BY CUSTOMERS.
///
/// <H2><CENTER>&COPY; COPYRIGHT MINDMOTION </CENTER></H2>
////////////////////////////////////////////////////////////////////////////////
// Define to prevent recursive inclusion  --------------------------------------
#define _TIM1_PWM_SHIFT_C_

// Files includes  -------------------------------------------------------------
#include "main.h"
extern u32 SystemCoreClock;
////////////////////////////////////////////////////////////////////////////////
/// @brief  Timer Pin Config
/// @param  None
/// @retval None.
////////////////////////////////////////////////////////////////////////////////
void TIM1_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    RCC_AHBPeriphClockCmd(RCC_AHBENR_GPIOA, ENABLE);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource0, GPIO_AF_2);
    
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_0;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);

}


////////////////////////////////////////////////////////////////////////////////
/// @brief  time initialization configuration
/// @note   It must be careful of the Chip Version.
/// @param  psc: Clock frequency division value.
/// @param  arr: Preloading value.
/// @retval None.
////////////////////////////////////////////////////////////////////////////////
// void TIM1_PWM_Shift_Init(u16 arr, u16 psc)
// {
//     TIM_TimeBaseInitTypeDef  TIM_TimeBaseStruct;
//     TIM_OCInitTypeDef  TIM_OCInitStruct;
//     RCC_APB1PeriphClockCmd(RCC_APB1ENR_TIM1, ENABLE);
//     TIM_TimeBaseStructInit(&TIM_TimeBaseStruct);
//     TIM_TimeBaseStruct.TIM_Period = arr;
//     TIM_TimeBaseStruct.TIM_Prescaler = psc;
//     //Setting Clock Segmentation
//     TIM_TimeBaseStruct.TIM_ClockDivision = TIM_CKD_DIV1;
//     TIM_TimeBaseStruct.TIM_RepetitionCounter = 0;
//     ///TIM Upward Counting Mode
//     TIM_TimeBaseStruct.TIM_CounterMode = TIM_CounterMode_CenterAligned1;
//     TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStruct);

//     TIM_OCStructInit(&TIM_OCInitStruct);
//     //Select Timer Mode: TIM Pulse Width Modulation Mode 2
//     TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM2;
//     TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Disable;
//     TIM_OCInitStruct.TIM_OutputNState = TIM_OutputNState_Enable;
//     //Setting the Pulse Value of the Capture Comparison Register to be Loaded
//     TIM_OCInitStruct.TIM_Pulse = arr;
//     //Output polarity: TIM output is more polar
//     TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;

//     TIM_OC3Init(TIM1, &TIM_OCInitStruct);
//     TIM_PWMShiftConfig(TIM1, TIM_PDER_CCR3SHIFTEN, ENABLE);

//     TIM_OC3PreloadConfig(TIM1, TIM_OCPreload_Enable);
//     TIM_ARRPreloadConfig(TIM1, ENABLE);
//     TIM_CtrlPWMOutputs(TIM1, ENABLE);

//     TIM_Cmd(TIM1, ENABLE);
// }

/*----------------PSAM------------------*/

// 定义GPIO模式切换函数
static void PSAM_SetPinMode(uint16_t pin, GPIOMode_TypeDef mode)
{
    GPIO_InitTypeDef GPIO_InitStruct;

    GPIO_InitStruct.GPIO_Pin = pin;
    GPIO_InitStruct.GPIO_Mode = mode;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);
}

void PSAM_GPIO_Config(void)
{
    RCC_AHBPeriphClockCmd(RCC_AHBENR_GPIOA, ENABLE);

    GPIO_PinAFConfig(GPIOA, GPIO_PinSource1, GPIO_AF_2);
    // PA1 初始化为浮空输入（默认接收模式）
    PSAM_SetPinMode(GPIO_Pin_1, GPIO_Mode_IN_FLOATING);

    // RST引脚配置
    PSAM_SetPinMode(GPIO_Pin_4, GPIO_Mode_Out_PP);
}

void TIM1_PWM_Shift_Init(u16 arr, u16 psc)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
    TIM_OCInitTypeDef TIM_OCInitStruct;
    RCC_APB1PeriphClockCmd(RCC_APB1ENR_TIM1, ENABLE);
    TIM_TimeBaseStructInit(&TIM_TimeBaseStruct);
    TIM_TimeBaseStruct.TIM_Period = arr;
    TIM_TimeBaseStruct.TIM_Prescaler = psc;
    // Setting Clock Segmentation
    TIM_TimeBaseStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStruct.TIM_RepetitionCounter = 0;
    /// TIM Upward Counting Mode
    TIM_TimeBaseStruct.TIM_CounterMode = TIM_CounterMode_CenterAligned1;
    TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStruct);

    TIM_OCStructInit(&TIM_OCInitStruct);
    // Select Timer Mode: TIM Pulse Width Modulation Mode 2
    TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM2;
    TIM_OCInitStruct.TIM_OutputState = TIM_OutputState_Disable;
    TIM_OCInitStruct.TIM_OutputNState = TIM_OutputNState_Enable;
    // Setting the Pulse Value of the Capture Comparison Register to be Loaded
    TIM_OCInitStruct.TIM_Pulse = arr;
    // Output polarity: TIM output is more polar
    TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;

    TIM_OC3Init(TIM1, &TIM_OCInitStruct);
    TIM_PWMShiftConfig(TIM1, TIM_PDER_CCR3SHIFTEN, ENABLE);

    TIM_OC3PreloadConfig(TIM1, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(TIM1, ENABLE);
    TIM_CtrlPWMOutputs(TIM1, ENABLE);

    TIM_Cmd(TIM1, ENABLE);
}

void PSAM_CLK_Init(void)
{
    // 1. 使能TIM1和GPIO时钟（TIM1_CH3N默认对应PA0）
    RCC_APB1PeriphClockCmd(RCC_APB1ENR_TIM1, ENABLE);

    // 2. 配置PA0为TIM1_CH3N输出（复用推挽）
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource0, GPIO_AF_2);
    PSAM_SetPinMode(GPIO_Pin_0, GPIO_Mode_AF_PP);

    // 3. 配置TIM1时基（系统时钟48MHz，目标3.5795MHz）
    TIM1_PWM_Shift_Init(515, 12);
}

void PSAM_UART2_Init(void)
{
    UART_InitTypeDef UART_InitStruct;
    UART_StructInit(&UART_InitStruct);

    UART_InitStruct.BaudRate = 9600; // PSAM常用波特率
    UART_InitStruct.WordLength = UART_WordLength_8b;
    UART_InitStruct.StopBits = UART_StopBits_1_5;
    UART_InitStruct.Parity = UART_Parity_Even; // 智能卡常用偶校验
    UART_InitStruct.Mode = UART_GCR_RX | UART_GCR_TX;
    UART_InitStruct.HWFlowControl = UART_HWFlowControl_None;
    UART_Init(UART2, &UART_InitStruct);

    UART_SmartCardCmd(UART2, ENABLE); // 使能智能卡模式
    UART_SetGuardTime(UART2, 0x1F);   // 根据PSAM要求设置保护时间
    UART_Cmd(UART2, ENABLE);          // 使能UART2
}

// 切换到发送模式（PA1为推挽输出）
void PSAM_Set_TX_Mode(void)
{
    PSAM_SetPinMode(GPIO_Pin_1, GPIO_Mode_AF_PP);
}

// 切换到接收模式（PA1为浮空输入）
void PSAM_Set_RX_Mode(void)
{
    PSAM_SetPinMode(GPIO_Pin_1, GPIO_Mode_IN_FLOATING);
}

void PSAM_Reset(void)
{
    uint32_t start_time = g_time_count;
    // 1. 确保VCC已稳定（硬件控制）
    // 2. 启动CLK信号（TIM1_CH3N输出3.5795MHz）
    PSAM_CLK_Init(); // 参考前文的TIM1配置

    // 3. RST拉低（PA4）
    GPIO_ResetBits(GPIOA, GPIO_Pin_4);
    DELAY_Ms(12); // 保持低电平12ms（大于11.2ms）

    // 4. RST拉高
    GPIO_SetBits(GPIOA, GPIO_Pin_4);

    // // 5. 等待ATR（超时时间约200ms）
    // while ((g_time_count - start_time) < 200)
    // {
    //     if (UART_GetFlagStatus(UART2, UART_FLAG_RXAVL) == SET)
    //     {
    //         // 读取ATR数据
    //         break;
    //     }
    // } // 等待PSAM上电复位
}

int PSAM_SendAPDU(uint8_t *cmd, uint8_t len)
{
    uint8_t i = 0;
    if (cmd == NULL || len == 0)
        return USER_ERROR;

    PSAM_Set_TX_Mode(); // 切换到发送模式
    for (i = 0; i < len; i++)
    {
        UART_SendData(UART2, cmd[i]);
        while (UART_GetFlagStatus(UART2, UART_FLAG_TXEMPTY) == RESET)
            ; // 等待发送完成
    }
    PSAM_Set_RX_Mode(); // 切回接收模式
    return USER_OK;
}

int PSAM_RecvResp(uint8_t *buf, uint8_t maxlen)
{
    uint8_t cnt = 0;
    uint32_t start_time = g_time_count;

    if (buf == NULL || maxlen == 0)
        return USER_ERROR;

    while (cnt < maxlen)
    {
        if (UART_GetFlagStatus(UART2, UART_FLAG_RXAVL) == SET)
        {
            buf[cnt++] = UART_ReceiveData(UART2);
        }
        // 超时处理，假设1秒超时
        if ((g_time_count - start_time) > 2000) // 2秒超时
        {
            break;
        }
    }
    return cnt;
}
// PSAM初始化
int PSAM_Init(void)
{
    PSAM_GPIO_Config();
    PSAM_UART2_Init();
    PSAM_Reset();
    return USER_OK;
}

void PSAM_Test(void)
{
    uint8_t apdu_cmd[] = {0x00, 0xA4, 0x04, 0x00, 0x08, 0xA0, 0x00, 0x00, 0x00, 0x18, 0x43, 0x4D, 0x00};
    uint8_t resp[32];
    PSAM_SendAPDU(apdu_cmd, sizeof(apdu_cmd));
    PSAM_RecvResp(resp, sizeof(resp));
    // 处理resp数据
}
// PSAM数据交换检查
int PSAMDataExchangeCheck(unsigned char *ptCmd)
{
    unsigned char Status;
    unsigned char TPDU_Send[128];
    uint8_t len = ptCmd[2] - 2;

    if (ptCmd == NULL)
        return USER_ERROR;

    // 长度检查
    if (len > 128 || len <= 0)
        return USER_ERROR;

    memcpy(TPDU_Send, &ptCmd[5], len);

    SendBuf(TPDU_Send, len);

    if (PSAM_SendAPDU(TPDU_Send, len) != USER_OK)
        return USER_ERROR;

    DELAY_Ms(10);
    Status = PSAM_RecvResp(TPDU_Send, sizeof(TPDU_Send));

    // 响应检查逻辑
    if (Status >= 2 && Status <= sizeof(TPDU_Send))
    {
        if (TPDU_Send[Status - 2] == 0x90 && TPDU_Send[Status - 1] == 0x00)
        {
            ptCmd[2] = Status;
            memcpy(&ptCmd[5], TPDU_Send, Status);
            return USER_OK;
        }
    }
    return USER_ERROR;
}

/// @}


/// @}

/// @}



