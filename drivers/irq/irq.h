/**
* SPDX-License-Identifier: Apache-2.0
*
* Copyright 2025 Synaptics Incorporated
*
* Licensed under the Apache License, Version 2.0 (the "License");
* you may not use this file except in compliance with the License.
* You may obtain a copy of the License at
*
*     http://www.apache.org/licenses/LICENSE-2.0
*
* Unless required by applicable law or agreed to in writing, software
* distributed under the License is distributed on an "AS IS" BASIS,
* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
* See the License for the specific language governing permissions and
* limitations under the License.
*/


/**
 * @file	irq.h
 * @brief	General irq functionalities
 * @details	Header file of IRQ driver, contains definitions, function declarations for IRQ
 */

#ifndef _IRQ_H_
#define _IRQ_H_

#ifdef __cplusplus
extern "C" {
#endif


//****************************** Include files *********************************

#include <stdint.h>
#include "dev_common.h"
#include "syna_device.h"

//**************************** Macro definitions *******************************

#define PRIO_GROUP								2

#define IRQ_CORTEX_LOWEST_PRIORITY				((1UL << __NVIC_PRIO_BITS) - 1UL)
#define IRQ_DEFAULT_INT_PRIORITY				(IRQ_CORTEX_LOWEST_PRIORITY - 1U)	// 1 above the lowest

//*************************** Function Declarations ****************************

/**
 * @brief	Initialize the IRQ component
 *
 * @note	MUST be called during system initialization
 */
void irq_init(void);

/**
 * @brief	Set IRQ priority for a given IRQ number
 *
 * @param	irq      - IRQ number
 * @param	priority - new priority value
 *
 * @return	0 on success
 */
ISR_CODE int irq_set_priority(uint32_t irq, uint32_t priority);

/**
 * @brief	disables all interrupts
 * @detais	This function disables all interrupts
 *
 * @return	interrupt mask of previously enabled interrupts
 */
uint32_t irq_disable_all(void);

/**
 * @brief	restore interrupts
 * @detais	This function restores interrupts
 *
 * @param	prio - mask of interrupts to restore
 */
void irq_restore_all(uint32_t primask);


#ifdef __cplusplus
}
#endif

#endif     // _IRQ_H_
