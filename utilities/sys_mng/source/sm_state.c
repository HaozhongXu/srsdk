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
 * \file    sm_state.c
 *
 * \brief   This file contains functions for managing system state in the system manager.
 *
 */
/*******************************************************************************
*                              Include files
*******************************************************************************/
#include "sm_type.h"
#include "sm_io.h"
#include "sm_state.h"

/*****************************************************************************
*                             Variable definitions
******************************************************************************/
static int32_t sys_state = 0;
static mv_soc_state_t flag_set = 0;

/* New power management state to support MCU + ACORE PERIF LP Display usecase */
static int32_t vcore_keep_alive = MV_VCORE_NOT_KEEP_ALIVE;
/******************************************************************************
*                             Function definitions
******************************************************************************/

/**
 * \brief Sets the current A-core (VCORE) state.
 * \param state The new A-core (VCORE) state.
 */
void mv_set_vcore_state(int32_t state)
{
    vcore_keep_alive = state;
}

/**
 * \brief Gets the current A-core (VCORE) state.
 * \return The current A-core (VCORE) state.
 */
int32_t mv_get_vcore_state(void)
{
    return vcore_keep_alive;
}

/**
 * \brief Sets the current system state.
 * \param state The new system state.
 */
void mv_sm_set_state(int32_t state)
{
	sys_state = state;
}

/**
 * \brief Gets the current system state.
 * \return The current system state.
 */
int32_t mv_sm_get_state(void)
{
	return sys_state;
}

/**
 * \brief Sets the boot flag.
 * \param bootflag The boot flag value.
 */
void mv_sm_set_boot_flag(uint32_t bootflag)
{
    flag_set = bootflag;
}

/**
 * \brief Gets the boot flag.
 * \return The boot flag value.
 */
uint32_t mv_sm_get_boot_flag(void)
{
    return flag_set;
}
