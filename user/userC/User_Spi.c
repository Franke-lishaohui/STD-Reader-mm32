#include "User_Spi.h"
#include "delay.h"
#include "fm175xx.h"
void USER_SPI_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_AHBPeriphClockCmd(RCC_AHBENR_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin = SPI_CS_PIN | SPI_CLK_PIN | SPI_MOSI_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = SPI_MISO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = SPI_RSTPD_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
}
/*********************************************************************************************************
** Function name:       spi_GetReg
** Descriptions:        SPI¶Á¶Á¿¨Ð¾Æ¬¼Ä´æÆ÷º¯Êý
** input parameters:    ucRegAddr£º¼Ä´æÆ÷µØÖ·
** output parameters:   ÎÞ
** Returned value:      Ä¿±ê¼Ä´æÆ÷µÄÖµ
*********************************************************************************************************/
uint8_t spi_GetReg(uint8_t ucRegAddr)
{
    unsigned char i, ucAddr;
    unsigned char ucResult = 0x00;

    GPIO_ResetBits(SPI_CLK_PORT, SPI_CLK_PIN);
    GPIO_ResetBits(SPI_CS_PORT, SPI_CS_PIN);
    ucAddr = ((ucRegAddr << 1) & 0x7E) | 0x80;
    //    SPI_Delay(1);
    for (i = 8; i > 0; i--)
    {
        if ((ucAddr & 0x80) == 0x80)
            GPIO_SetBits(SPI_MOSI_PORT, SPI_MOSI_PIN);
        else
            GPIO_ResetBits(SPI_MOSI_PORT, SPI_MOSI_PIN);
        //        SPI_Delay(1);
        GPIO_SetBits(SPI_CLK_PORT, SPI_CLK_PIN);
        ucAddr <<= 1;
        //        SPI_Delay(1);
        GPIO_ResetBits(SPI_CLK_PORT, SPI_CLK_PIN);
    }

    //	SPI_Delay(1);

    for (i = 8; i > 0; i--)
    {
        GPIO_SetBits(SPI_CLK_PORT, SPI_CLK_PIN);
        ucResult <<= 1;
        if (GPIO_ReadInputDataBit(SPI_MISO_PORT, SPI_MISO_PIN))
            ucResult |= 0x01;
        //        SPI_Delay(1);
        GPIO_ResetBits(SPI_CLK_PORT, SPI_CLK_PIN);
        //		SPI_Delay(1);
    }
    GPIO_SetBits(SPI_CS_PORT, SPI_CS_PIN);
    GPIO_SetBits(SPI_CLK_PORT, SPI_CLK_PIN);
    return ucResult;
}
/*********************************************************************************************************
** Function name:       spi_SetReg
** Descriptions:        SPIÐ´¶Á¿¨Ð¾Æ¬¼Ä´æÆ÷º¯Êý
** input parameters:    Address£º¼Ä´æÆ÷µØÖ·
**                      value£ºÒªÐ´ÈëµÄÖµ
** output parameters:   ÎÞ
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
        //        SPI_Delay(1);
        GPIO_SetBits(SPI_CLK_PORT, SPI_CLK_PIN);
        ucAddr <<= 1;
        //        SPI_Delay(1);
        GPIO_ResetBits(SPI_CLK_PORT, SPI_CLK_PIN);
    }
    for (i = 8; i > 0; i--)
    {
        if ((value & 0x80) == 0x80)
            GPIO_SetBits(SPI_MOSI_PORT, SPI_MOSI_PIN);
        else
            GPIO_ResetBits(SPI_MOSI_PORT, SPI_MOSI_PIN);
        //        SPI_Delay(1);
        GPIO_SetBits(SPI_CLK_PORT, SPI_CLK_PIN);
        value <<= 1;
        //        SPI_Delay(1);
        GPIO_ResetBits(SPI_CLK_PORT, SPI_CLK_PIN);
    }
    GPIO_SetBits(SPI_CS_PORT, SPI_CS_PIN);
    GPIO_SetBits(SPI_CLK_PORT, SPI_CLK_PIN);

    return USER_OK;
}
