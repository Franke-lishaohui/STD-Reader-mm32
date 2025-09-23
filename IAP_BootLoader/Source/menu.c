/*!
 * @file        menu.c
 * @brief       Display a usart menu to user and include IAP download and upload and area jump operation
 * @version     V1.0.0
 * @date        2022-09-20
 * @attention
 *
 *  Copyright (C) 2022 Geehy Semiconductor
 *
 *  You may not use this file except in compliance with the
 *  GEEHY COPYRIGHT NOTICE (GEEHY SOFTWARE PACKAGE LICENSE).
 *
 *  The program is only for reference, which is distributed in the hope
 *  that it will be useful and instructional for customers to develop
 *  their software. Unless required by applicable law or agreed to in
 *  writing, the program is distributed on an "AS IS" BASIS, WITHOUT
 *  ANY WARRANTY OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the GEEHY SOFTWARE PACKAGE LICENSE for the governing permissions
 *  and limitations under the License.
 */

/* Includes */
#include "common.h"
#include "main.h"

uint8_t filek[1024] = {0};
uint8_t FileN[FILE_NAME_MAX];
uint32_t FlashProtection = 0;

/*!
 * @brief       Download a file via serial port
 * @param       Application : APP1 or APP2
 * @retval      None
 * @note
 */
void Download(void)
{
    // uint8_t Number[10] = {0}, i = 0;
    // uint32_t timeout = 0xFFFF;
    int32_t Size = 0;
    uint32_t res_write = 0;

    // SendString(">> Waiting for the file to be sent ... (press 'a' to abort)\r\n");
    Size = recceiveFile(&filek[0]);
    // while (timeout-- > 0);

    switch (Size)
    {
        case -3:
            // SendString(">> Operation aborted!.\r\n");
            break;

        case -2:
            // SendString(">> Verification failed!\r\n");
            break;

        case -1:
            // SendString(">> The file is too large!\r\n");
            break;

        default:
            // SendString(">> Programming Completed Successfully!\r\n");
            Delay();
            FLASH_ErasePage(UPDATE_FLAG_ADDRESS);
            res_write = FLASH_IAP_Write((uint32_t *)UPDATE_FLAG_ADDRESS, (uint32_t*)0xFFFFFFFF, 1);
            Send_Char((uint8_t)((res_write >> 24) & 0xFF));
            Send_Char((uint8_t)((res_write >> 16) & 0xFF));
            Send_Char((uint8_t)((res_write >> 8) & 0xFF));
            Send_Char((uint8_t)(res_write & 0xFF));
        
            FLASH_Lock();
            Delay_Ex(3000);
            Jump_to_App();
            break;
    }
}
