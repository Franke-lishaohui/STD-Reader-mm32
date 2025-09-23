#ifndef __USER_SPI_H
#define __USER_SPI_H

// SPI_CS    PA5
#define SPI_CS_PORT GPIOA
#define SPI_CS_PIN GPIO_Pin_5

// SPI_CLK    PA8
#define SPI_CLK_PORT GPIOA
#define SPI_CLK_PIN GPIO_Pin_8

// MISO    PA7
#define SPI_MISO_PORT GPIOA
#define SPI_MISO_PIN GPIO_Pin_7

// MOSI    PA9
#define SPI_MOSI_PORT GPIOA
#define SPI_MOSI_PIN GPIO_Pin_9

// TPD
// RSTPD    PA6
#define SPI_RSTPD_PORT GPIOA
#define SPI_RSTPD_PIN GPIO_Pin_6
#define CD_SetTPD() GPIO_SetBits(SPI_RSTPD_PORT, SPI_RSTPD_PIN)   //!< TPD 置位
#define CD_ClrTPD() GPIO_ResetBits(SPI_RSTPD_PORT, SPI_RSTPD_PIN) //!< TPD 清零

// NSS
#define CD_EnNSS() GPIO_ResetBits(SPI_CS_PORT, GPIO_Pin_4) //!< SPI 通信NSS 使能（清零）
#define CD_DisNSS() GPIO_SetBits(SPI_CS_PORT, GPIO_Pin_4)  //!< SPI 通信NSS 禁止（置位）

extern uint8_t g_card_leaved; // 卡片离开标志

extern void USER_SPI_Init(void);
extern uint8_t spi_GetReg(uint8_t ucRegAddr);
extern uint8_t spi_SetReg(uint8_t Address, uint8_t value);
extern void IC_Reader_reset(void);
#endif
