#include "main.h"

uint8_t g_card_leaved = 0; // 卡片离开标志

// 17580初始化
void IC_Reader_reset(void)
{
    /* 17580初始化 */
    pcd_RST();
    Pcd_ConfigISOType(1);
    Set_Rf(3);
}

/**
 * @brief 初始化用户自定义的SPI接口及相关GPIO、中断配置
 *
 * 该函数完成以下功能：
 * 1. 配置SPI通信所需的GPIO引脚（CS、CLK、MOSI、MISO）；
 * 2. 配置额外的控制引脚（如RSTPD）；
 * 3. 配置一个输入引脚并启用外部中断（EXTI）；
 * 4. 初始化NVIC以允许对应中断；
 * 5. 写寄存器初始化RF模块的中断标志。
 *
 * @param 无
 * @return 无
 */
void USER_SPI_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_AHBPeriphClockCmd(RCC_AHBENR_GPIOA, ENABLE);

    /* 配置SPI相关引脚的复用功能 */
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource5, GPIO_AF_0);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource7, GPIO_AF_0);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource8, GPIO_AF_0);
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource9, GPIO_AF_0);

    /* 配置SPI_CS_PIN、SPI_CLK_PIN、SPI_MOSI_PIN为推挽输出模式 */
    GPIO_InitStructure.GPIO_Pin = SPI_CS_PIN | SPI_CLK_PIN | SPI_MOSI_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* 配置SPI_MISO_PIN为浮空输入模式 */
    GPIO_InitStructure.GPIO_Pin = SPI_MISO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* 配置SPI_RSTPD_PIN为推挽输出模式 */
    GPIO_InitStructure.GPIO_Pin = SPI_RSTPD_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* 向ComIrqReg寄存器写入0x80，清除RF模块的中断标志 */
    Write_Reg(ComIrqReg, 0x80);
}


/*********************************************************************************************************
** Function name:       spi_GetReg
** Descriptions:        SPI读读卡芯片寄存器函数
** input parameters:    ucRegAddr：寄存器地址
** output parameters:   无
** Returned value:      目标寄存器的值
*********************************************************************************************************/
uint8_t spi_GetReg(uint8_t ucRegAddr)
{
    unsigned char i, ucAddr;
    unsigned char ucResult = 0x00;

    GPIO_ResetBits(SPI_CLK_PORT, SPI_CLK_PIN);
    GPIO_ResetBits(SPI_CS_PORT, SPI_CS_PIN);
    ucAddr = ((ucRegAddr << 1) & 0x7E) | 0x80;
    for (i = 8; i > 0; i--)
    {
        if ((ucAddr & 0x80) == 0x80)
            GPIO_SetBits(SPI_MOSI_PORT, SPI_MOSI_PIN);
        else
            GPIO_ResetBits(SPI_MOSI_PORT, SPI_MOSI_PIN);
        GPIO_SetBits(SPI_CLK_PORT, SPI_CLK_PIN);
        ucAddr <<= 1;
        GPIO_ResetBits(SPI_CLK_PORT, SPI_CLK_PIN);
    }

    for (i = 8; i > 0; i--)
    {
        GPIO_SetBits(SPI_CLK_PORT, SPI_CLK_PIN);
        ucResult <<= 1;
        if (GPIO_ReadInputDataBit(SPI_MISO_PORT, SPI_MISO_PIN))
            ucResult |= 0x01;
        GPIO_ResetBits(SPI_CLK_PORT, SPI_CLK_PIN);
    }
    GPIO_SetBits(SPI_CS_PORT, SPI_CS_PIN);
    GPIO_SetBits(SPI_CLK_PORT, SPI_CLK_PIN);
    return ucResult;
}
/*********************************************************************************************************
** Function name:       spi_SetReg
** Descriptions:        SPI写读卡芯片寄存器函数
** input parameters:    Address：寄存器地址
**                      value：要写入的值
** output parameters:   无
** Returned value:      TRUE
*********************************************************************************************************/
uint8_t spi_SetReg(uint8_t Address, uint8_t value)
{
    unsigned char i, ucAddr;
    GPIO_ResetBits(SPI_CLK_PORT, SPI_CLK_PIN);
    GPIO_ResetBits(SPI_CS_PORT, SPI_CS_PIN);
    ucAddr = ((Address << 1) & 0x7E);

    for (i = 8; i > 0; i--)
    {
        if ((ucAddr & 0x80) == 0x80)
            GPIO_SetBits(SPI_MOSI_PORT, SPI_MOSI_PIN);
        else
            GPIO_ResetBits(SPI_MOSI_PORT, SPI_MOSI_PIN);
        GPIO_SetBits(SPI_CLK_PORT, SPI_CLK_PIN);
        ucAddr <<= 1;
        GPIO_ResetBits(SPI_CLK_PORT, SPI_CLK_PIN);
    }
    for (i = 8; i > 0; i--)
    {
        if ((value & 0x80) == 0x80)
            GPIO_SetBits(SPI_MOSI_PORT, SPI_MOSI_PIN);
        else
            GPIO_ResetBits(SPI_MOSI_PORT, SPI_MOSI_PIN);
        GPIO_SetBits(SPI_CLK_PORT, SPI_CLK_PIN);
        value <<= 1;
        GPIO_ResetBits(SPI_CLK_PORT, SPI_CLK_PIN);
    }
    GPIO_SetBits(SPI_CS_PORT, SPI_CS_PIN);
    GPIO_SetBits(SPI_CLK_PORT, SPI_CLK_PIN);

    return USER_OK;
}
