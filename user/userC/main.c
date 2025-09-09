#include "include.h"
char G_Reader_Mode = 0x00;	 // 读卡模式
#define MAX_RETRY 3			 // 最大重试次数
uint8_t g_CPU_card_rats = 0; // CPU卡RATS标志
void IC_Reader_init(void)
{
	/* 17580初始化 */
	pcd_RST();
	Pcd_ConfigISOType(0);
	Set_Rf(3);
}

// IWDG 初始化函数
void IWDG_Init(void)
{
	// 配置看门狗时钟为LSI（低速内部时钟）
	RCC_LSICmd(ENABLE); // 启用LSI时钟
	while (RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET)
		; // 等待LSI稳定

	IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable); // 允许访问IWDG寄存器
	IWDG_SetPrescaler(IWDG_Prescaler_64);		  // 设置分频系数，时钟频率 = LSI / 64
	IWDG_SetReload(0x3FF);						  // 设置重装载值，约1秒超时时间（具体时间取决于LSI频率）
	IWDG_ReloadCounter();						  // 重装载计数器
	IWDG_Enable();								  // 启用看门狗
}

int main(void)
{
	uint8_t status = 0;
	// 获取CPU卡随机数
	const uint8_t buff[13] = {0xAA, 0x01, 0x07, 0x31, 0x01, 0x00, 0x84, 0x00, 0x00, 0x04, 0xB6, 0xC2, 0xA5};
	uint8_t buff1[50] = {0};
	uint8_t len;
	uint8_t card_type = 0x94;

	__enable_irq();
	delay_Init();
	UART1_Init(115200);
	Send(0x11);
	Send(0x22);
	Send(0x33);

	/* 看门狗初始化 */
	IWDG_Init();
	
	/*定时器初始化*/
	timer14_1ms_init();
	// timer3_100us_init();

	USER_SPI_Init();

	USER_GPIO_Init();

	/* 17580初始化 */
	IC_Reader_init();

	User_FLASH_Erase_u32(FLASH_APP_UPDATE); // 清除升级标志位
	User_Flash_Function();					// 读取FLASH参数设置
	set_led_lighting_ms(2000);

	while (1)
	{
		Feed_IDOG();
		if (!Read_Card_Timer)
		{
			g_CPU_card_rats = 0;
			Read_Card_Timer = 200; // 没200ms进行一次寻卡操作
			status = TypeA_CardActive(picc_atqa, picc_uid, picc_sak, 0x00);
			if (status == USER_OK)
			{
				// SendBuf(picc_atqa, 2);
				// SendBuf(picc_uid, 4); // 这里只发送4字节卡号
				// SendBuf(picc_sak, 1);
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
		}

		CommandRan();
	}
}
