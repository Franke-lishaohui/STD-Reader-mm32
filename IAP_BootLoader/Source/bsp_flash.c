/*!
 * @file        bsp_flash.c
 * @brief       Include IAP flash operation
 * @version     V1.0.0
 * @date        2022-09-20
 * @attention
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
#include "bsp_flash.h"

volatile FLASH_Status FLASHStatus = FLASH_COMPLETE;

/*!
 * @brief       Unlocks Flash for write access
 * @param       None
 * @retval      None
 */
void FLASH_IAP_Init(void)
{
    /* Unlock the flash memory */
    FLASH_Unlock();

    /* Clear all FLASH flags */
    FLASH_ClearFlag(FLASH_FLAG_PGERR | FLASH_FLAG_EOP | FLASH_FLAG_WRPRTERR);
}

/*!
 * @brief       Erase of all user flash area
 * @param       Application : APP1 or APP2
 * @retval      SUCCESS: user flash area successfully erased
 *              ERROR: error occurred
 */
uint32_t FLASH_IAP_Erase(void)
{
    uint32_t numberOfPage = 0x0;
    uint32_t eraseCounter = 0x0;
    uint32_t flashDestination = 0x0;

    numberOfPage = (USER_APP1_END_ADDRESS - USER_APP1_START_ADDRESS) / FLASH_PAGE_SIZE;
    flashDestination = USER_APP1_START_ADDRESS;

    for (eraseCounter = 0; (eraseCounter < numberOfPage) && (FLASHStatus == FLASH_COMPLETE); eraseCounter++)
    {
        FLASHStatus = FLASH_ErasePage(flashDestination + (FLASH_PAGE_SIZE * eraseCounter));
    }

    return (SUCCESS);
}

/*!
 * @brief       Write the appoint data buffer in flash
 * @param       address: start address for writing data buffer
 * @param       data: pointer on data buffer
 * @param       length: length of data buffer (unit is 32-bit word)
 * @param       Application : APP1 or APP2
 * @retval      SUCCESS: data successfully written to Flash memory
 *              ERROR: Error occurred while writing data in Flash memory
 * @note        buffer data are 32-bit aligned
 */
uint32_t FLASH_IAP_Write(__IO uint32_t *address, uint32_t *data, uint16_t length)
{
    uint32_t i = 0;
    uint32_t addressEnd;

    addressEnd = USER_APP1_END_ADDRESS - 4;

    for (i = 0; i < length; i++)
    {
        if (*address > addressEnd)
        {
            return (ERROR);
        }

        /* The operation will be done by word and Check the written value*/
        if ((FLASH_ProgramWord(*address, *(uint32_t *)(data + i)) != FLASH_COMPLETE) || 
            (*(uint32_t *)*address != *(uint32_t *)(data + i)))
        {
            return (ERROR);
        }

        *address += 4;
    }

    return (SUCCESS);
}
