/*!
 * @file        menu.h
 * @brief       Header for menu.c module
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

/* Define to prevent recursive inclusion */
#ifndef __MENU_H
#define __MENU_H

/* Includes */
#include "main.h"
#include "bsp_flash.h"
#define MENU_WAIT_TIMEOUT  0xFFFFFF

/* extern variables*/
extern uint8_t FileN[];

/* function declaration*/
void Download(void);
void Select_Menu(void);

#endif
