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

#ifndef __SM_STATE_H__
#define __SM_STATE_H__

/*******************************************************************************
*                               Macro definitions
*******************************************************************************/
//FIXME: it's a message type. don't put it here
#define MV_SM_POWER_BOOT_MODE 8 // doubles as a message type code from bootloader to SM, telling normal/recovery

/* define System Manager state */
typedef enum
{
	// basic state
	MV_SM_STATE_ACTIVE = 0x0,
	MV_SM_STATE_LOWPOWERSTANDBY,
	MV_SM_STATE_NORMALSTANDBY,
	MV_SM_STATE_SUSPEND,

	MV_SM_STATE_ACTIVE_2_LOWPOWERSTANDBY = 0x10,
	MV_SM_STATE_ACTIVE_2_NORMALSTANDBY,
	MV_SM_STATE_ACTIVE_2_SUSPEND,

	MV_SM_STATE_STANDBY_2_ACTIVE = 0x20,

	MV_SM_STATE_COLD = 0xF0,
} mv_sm_state_t;

/* define soc state to notify bootflow */
typedef enum
{
	MV_SOC_STATE_POWERON = 0,

	MV_SOC_STATE_ACTIVE_2_LOWPOWERSTANDBY = 0x10, // not defined in old
	MV_SOC_STATE_ACTIVE_2_NORMALSTANDBY = 4, //MV_SoC_STATE_WARMDOWN_1
	MV_SOC_STATE_ACTIVE_2_SUSPEND = 0xA0,  // MV_SoC_STATE_WARMDOWN_2
	MV_SOC_STATE_SUSPEND_REQUEST = 0xA1,

	MV_SOC_STATE_SYSRESET_2_ACTIVE = 0xFF,
	MV_SOC_STATE_SYSRESET_2_LOWPOWERSTANDBY = 0x21,
	MV_SOC_STATE_SYSRESET_2_NORMALSTANDBY,

	MV_SOC_STATE_COLD_2_ACTIVE = 2, //MV_SoC_STATE_WARMUP_0 (deprecated)
	MV_SOC_STATE_LOWPOWERSTANDBY_2_ACTIVE = 7, //MV_SoC_STATE_WARMUP_FROM_DDR_OFF_1
	MV_SOC_STATE_NORMALSTANDBY_2_ACTIVE = 0x30, // not defined in old
	MV_SOC_STATE_SUSPEND_2_ACTIVE = 6, //MV_SoC_STATE_WARMUP_1
} mv_soc_state_t;


/* define VCORE power state MCU + A-SOC Peripherals are active */
typedef enum
{
    MV_VCORE_KEEP_ALIVE = 1,
    MV_VCORE_NOT_KEEP_ALIVE = 0,
} mv_vcore_state_t;

/*******************************************************************************
* Function Name: mv_sm_set_state
****************************************************************************//**
*
* Sets the current system state.
*
* \param state
* The new system state.
*******************************************************************************/
void mv_sm_set_state(int32_t state);

/*******************************************************************************
* Function Name: mv_sm_get_state
****************************************************************************//**
*
* Gets the current system state.
*
* \return
* The current system state.
*******************************************************************************/
int32_t mv_sm_get_state(void);

/*******************************************************************************
* Function Name: mv_sm_set_boot_flag
****************************************************************************//**
*
* Sets the boot flag.
*
* \param bootflag
* The boot flag value.
*******************************************************************************/
void mv_sm_set_boot_flag(uint32_t bootflag);

/*******************************************************************************
* Function Name: mv_sm_get_boot_flag
****************************************************************************//**
*
* Gets the boot flag.
*
* \return
* The boot flag value.
*******************************************************************************/
uint32_t mv_sm_get_boot_flag(void);

/*******************************************************************************
* Function Name: mv_get_vcore_state
****************************************************************************//**
* Gets the current A-core (VCORE) state.
*
* \return
* The current A-core (VCORE) state.
*******************************************************************************/
int32_t mv_get_vcore_state(void);

/*******************************************************************************
* Function Name: mv_set_vcore_state
****************************************************************************//**
* Sets the current A-core (VCORE) state.
*
* \param state
* The new A-core (VCORE) state.
*******************************************************************************/
void mv_set_vcore_state(int32_t state);

#endif /* __SM_STATE_H__ */
