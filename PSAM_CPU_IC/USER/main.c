////////////////////////////////////////////////////////////////////////////////
/// @file    main.c
/// @author  AE TEAM
/// @brief   THIS FILE PROVIDES ALL THE SYSTEM FUNCTIONS.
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

// Define to prevent recursive inclusion
#define _MAIN_C_

// Files includes
#include "main.h"

// 支持将向量表转移到SRAM
/**********************************function*******************************/
#define VECTOR_SIZE (0xC0) // 48个中断向量（每个占4字节）
#define APPLICATION_ADDRESS (uint32_t)(0x08000000 + 1024 * 8) // APP START ADDRESS
////////////////////////////////////////////////////////////////////////////////
/// @addtogroup MM32_Example_Layer
/// @{

////////////////////////////////////////////////////////////////////////////////
/// @addtogroup MM32_RESOURCE
/// @{

////////////////////////////////////////////////////////////////////////////////
/// @addtogroup MM32_Exported_Constants
/// @{

/// @}

extern u32 SystemCoreClock;

char G_Reader_Mode = 0x00;   // 读卡模式
#define MAX_RETRY 3          // 最大重试次数
uint8_t g_CPU_card_rats = 0; // CPU卡RATS标志

////////////////////////////////////////////////////////////////////////////////
/// @addtogroup MM32_Hardware_Abstract_Layer
/// @{

////////////////////////////////////////////////////////////////////////////////
/// @addtogroup IWDG
/// @{

////////////////////////////////////////////////////////////////////////////////
/// @addtogroup IWDG_Exported_Functions
/// @{

////////////////////////////////////////////////////////////////////////////////
/// @brief  delay nTime ms
/// @note   get x times.
/// @param  nTime  nTime ms.
/// @retval None.
////////////////////////////////////////////////////////////////////////////////
void deleyNop(u32 DlyTime)
{
    u32 i, j;
    for(i = 0; i < DlyTime; i++) {
        for(j = 0; j < 100; j++) {
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
            __NOP();
        }
    }
}
////////////////////////////////////////////////////////////////////////////////
/// @brief  Set IWDG on
/// @param  IWDG_Prescaler     prescaler value
///         Reload      reload value
/// @retval None
////////////////////////////////////////////////////////////////////////////////
void Write_Iwdg_ON(u16 IWDG_Prescaler, u16 Reload)
{
    //Start the internal low-speed clock and wait for the clock to be ready
    RCC_LSICmd(ENABLE);
    while(RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET);

    //Setting Clock Pre-division Frequency
    PVU_CheckStatus();
    IWDG_WriteAccessCmd(0x5555);
    IWDG_SetPrescaler(IWDG_Prescaler);

    //Setting overload register values
    RVU_CheckStatus();
    IWDG_WriteAccessCmd(0x5555);
    IWDG_SetReload(Reload & 0xfff);

    //Loading and Enabling Counter
    IWDG_ReloadCounter();
    IWDG_Enable();
}

////////////////////////////////////////////////////////////////////////////////
/// @brief  write IWDG relaod value -- feed watch dog
/// @param  None
/// @retval None
////////////////////////////////////////////////////////////////////////////////
void Write_Iwdg_RL(void)
{
    IWDG_ReloadCounter();
}
////////////////////////////////////////////////////////////////////////////////
/// @brief  IWDG_Reset test
/// @note   None.
/// @param  None.
/// @retval None.
////////////////////////////////////////////////////////////////////////////////
void IWDG_ResetTest(void)
{
    // Check if the system has resumed from IWDG reset
    if (RCC_GetFlagStatus(RCC_FLAG_IWDGRST) != RESET) {
        // IWDGRST flag set
        printf("IWDGRST\r\n");
        // Clear reset flags
        RCC_ClearFlag();
    }
    else {
        // IWDGRST flag is not set

    }
    deleyNop(1000);

    //Configuration LSI32 frequency division, counter initial value is 0x7ff,
    //reset time is about 1.6s.
    Write_Iwdg_ON(IWDG_Prescaler_32, 0xFFF);

}

// 处理刷卡流程
void deal_card_swipe(void)
{
    const uint8_t buff[13] = {0xAA, 0x01, 0x07, 0x31, 0x01, 0x00, 0x84, 0x00, 0x00, 0x04, 0xB6, 0xC2, 0xA5};
    uint8_t status = 0;
    uint8_t buff1[50] = {0};
    uint8_t len;
    uint8_t card_type = 0x94;

    g_CPU_card_rats = 0;
    Read_Card_Timer = 200; // 没200ms进行一次寻卡操作
    status = TypeA_CardActive(picc_atqa, picc_uid, picc_sak, 0x00);
    if (status == USER_OK)
    {
        if ((picc_sak[0] & 0x20) == 0x20)
        {
            card_type = 0x95;
        }
        else
        {
            card_type = 0x94;
        }
        // 读CPU卡
        if (G_Reader_Mode == 0x01)
        {
            if (card_type == 0x95)
            {
                status = CPU_CARD_Rats(0x02, 0x80, &len, buff1);
                if (status == USER_OK)
                {
                    g_CPU_card_rats = 1;
                    memcpy(buff1, buff, sizeof(buff));
                    status = CmdPiccDataExchange_check(buff1);
                }
            }
            else
            {
                status = USER_ERROR;
            }
        }
        /*直接发送数据*/
        if (status == USER_OK)
        {
            User_Card_Uid();
            memcpy(buff1, USER_CARD.UID.Uid, USER_CARD.UID.len);
            UART1_Send_WEDS(buff1, card_type, USER_CARD.UID.len);
            set_led_lighting_ms(500);
        }
        else
        {
            UART1_Send_WEDS(NULL, 0x00, 0x00);
        }
        TypeA_Halt(); // 停止
    }
    if (Off_Rf_Delay == 0)
    {
        Set_Rf(0); // 关闭射频
    	FM175X_SoftReset(); // 软件复位射频芯片
		Pcd_ConfigISOType(0);
        Off_Rf_Delay = OFF_RF_DELAY;
    }
    return;
}

////////////////////////////////////////////////////////////////////////////////
/// @brief  This function is main entrance.
/// @param  None.
/// @retval  0.
////////////////////////////////////////////////////////////////////////////////
s32 main(void)
{
    // 把48个中断向量拷贝到SRAM中，每个中断占4字节
    memcpy((void *)0x20000000, (void *)APPLICATION_ADDRESS, VECTOR_SIZE);
    // Enable the SYSCFG Peripheral Clock
    RCC_APB1PeriphClockCmd(RCC_APB1RSTR_SYSCFG, ENABLE);
    // Remap SRAM at 0x00000000 将SRAM中的向量表映射到0x0000000
    SYSCFG_MemoryRemapConfig(SYSCFG_MemoryRemap_SRAM);

    // 使能中断
    __set_PRIMASK(0);

    // 延时初始化
    DELAY_Init();

    // LED 初始化
    LED_Init();
    set_led_lighting_ms(2000);

    // UART 初始化
    UART1_Init(115200);
    Send(0x11);
    
    // Psam 初始化 
    // PSAM_Init();
    
    // 1ms定时器初始化
    timer14_1ms_init();
    Send(0x22);
    
    // SPI初始化
    USER_SPI_Init();
    
    // 17580初始化
    IC_Reader_reset(); 
    Send(0x33);

    // FLASH参数初始化
    User_FLASH_Erase_u32(FLASH_APP_UPDATE); // 清除升级标志位
    User_Flash_Function();                  // 读取FLASH参数设置

    IWDG_ResetTest();
    while (1)
    {
        // 喂狗
        Feed_IDOG();

        // Send((g_led_lighting_ms >> 24) & 0xff);
        // Send((g_led_lighting_ms >> 16) & 0xff);
        // Send((g_led_lighting_ms >> 8) & 0xff);
        // Send(g_led_lighting_ms & 0xff);

        // LED处理函数
        LED_Function();
        
        // 读卡处理
        if (!Read_Card_Timer)
        {
            deal_card_swipe();
        }
        
        // 处理通讯指令
        Deal_Comm_cmd();

        // 延时10ms
        DELAY_Ms(10); 
    }
}

/// @}

/// @}

/// @}
