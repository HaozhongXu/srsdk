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

#ifndef __SM_POWER_H__
#define __SM_POWER_H__

#include "sm_common.h"
#include "sm_type.h"

typedef enum
{
	/* warmdown */
	FLOW_ACTIVE_2_LOWPOWERSTANDBY = 0,   /*  */
	FLOW_ACTIVE_2_NORMALSTANDBY,
	FLOW_ACTIVE_2_SUSPEND,

	/* warmup */
	FLOW_LOWPOWERSTANDBY_2_ACTIVE,
	FLOW_NORMALSTANDBY_2_ACTIVE,
	FLOW_SUSPEND_2_ACTIVE,

	/* reset */
	FLOW_SYSRESET_2_LOWPOWERSTANDBY,
	FLOW_SYSRESET_2_NORMALSTANDBY,
	FLOW_SYSRESET_2_ACTIVE,

	/* cold boot */
	FLOW_COLD_2_LOWPOWERSTANDBY,

	FLOW_IDLE,
} sm_power_flow;

typedef enum
{
	STA_ENTERFLOW = 0,         /* enter flow */
	STA_POWERON,               /* power on soc */
	STA_POWEROFF,              /* power on soc */
	STA_POWEROK,               /* wait soc power ok */
	STA_ASSERT,                /* assert cpu */
	STA_DEASSERT,              /* deassert cpu */
	STA_WAITRSP,               /* wait for response from bootloader */
	STA_LEAVEFLOW,             /* leave flow */
	STA_INVALID,
} power_status;

/*SDRAM power mode*/
typedef enum
{
	SDRAM_PWR_OFF = 0,
	SDRAM_PWR_ON,
	SDRAM_PWR_REFRESH,
} sdram_pwr_mode;

typedef enum {
	UNKNOW = 0x0,
	REBOOT = 0x2,
	WATCHDOG = 0x4,
	KERNEL_PANIC = 0x8,
	NORMAL_FLOW = 0xFF,
} reboot_reason_state;

struct wakeup_info {
	int32_t wakeup_source;
	uint32_t payload[2];
};

typedef enum {
	KEY_NETFLIX = 0x4254004E,
	KEY_OTHERS = 0x42540000
} bt_wakeup_key;

/* power op */
/*******************************************************************************
* Function Name: soc_assert
****************************************************************************//**
*
* Asserts the SoC (puts it into a low power or reset state).
*
* \return
* 0 on success.
*******************************************************************************/
int32_t soc_assert(void);

/*******************************************************************************
* Function Name: soc_deassert
****************************************************************************//**
*
* Deasserts the SoC (brings it out of low power or reset state).
*
* \return
* 0 on success.
*******************************************************************************/
int32_t soc_deassert(void);

/*******************************************************************************
* Function Name: peripheral_assert
****************************************************************************//**
*
* Asserts peripherals (powers them down or puts them in low power mode).
*
* \return
* 0 on success.
*******************************************************************************/
int32_t peripheral_assert(void);

/*******************************************************************************
* Function Name: peripheral_deassert
****************************************************************************//**
*
* Deasserts peripherals (powers them up or brings them out of low power mode).
*
* \return
* 0 on success.
*******************************************************************************/
int32_t peripheral_deassert(void);

/*******************************************************************************
* Function Name: mv_sm_power_socpoweron
****************************************************************************//**
*
* Powers on the SoC.
*
* \return
* 0 on success.
*******************************************************************************/
int32_t mv_sm_power_socpoweron(void);

/*******************************************************************************
* Function Name: mv_sm_power_socpoweroff
****************************************************************************//**
*
* Powers off the SoC.
*
* \return
* 0 on success.
*******************************************************************************/
int32_t mv_sm_power_socpoweroff(void);

/*******************************************************************************
* Function Name: mv_sm_power_soc_power_status
****************************************************************************//**
*
* Checks the power status of the SoC.
*
* \return
* 0 indicating the status.
*******************************************************************************/
int32_t mv_sm_power_soc_power_status(void);

/*******************************************************************************
* Function Name: sm_setup_power_up_timer
****************************************************************************//**
*
* Sets up a timer for power up.
*
* \param msg
* Message for the timer.
*
* \return
* 0 on success.
*******************************************************************************/
int32_t sm_setup_power_up_timer(int32_t msg, bool aon_timer);

/*******************************************************************************
* Function Name: sm_get_warmup_remain_time
****************************************************************************//**
*
* Gets the remaining time for warmup.
*
* \return
* Remaining time.
*******************************************************************************/
int32_t sm_get_warmup_remain_time(void);

/*******************************************************************************
* Function Name: sm_setup_power_down_timer
****************************************************************************//**
*
* Sets up a timer for power down.
*
* \param msg
* Message for the timer.
*
* \return
* 0 on success.
*******************************************************************************/
int32_t sm_setup_power_down_timer(int32_t msg);

/*******************************************************************************
* Function Name: sm_set_reboot_reason
****************************************************************************//**
*
* Sets the reboot reason.
*
* \param reboot_reason
* The reason for reboot.
*******************************************************************************/
void sm_set_reboot_reason(uint32_t reboot_reason);

/*******************************************************************************
* Function Name: mv_sm_get_linux_state
****************************************************************************//**
*
* Gets the current state of Linux readiness.
*
* \return
* True if Linux is ready, false otherwise.
*******************************************************************************/
bool mv_sm_get_linux_state(void);

/*******************************************************************************
* Function Name: mv_sm_power_enterflow
****************************************************************************//**
*
* Enters a specified power flow state.
*
* \param flow
* The power flow to enter.
*
* \return
* Result of the operation.
*******************************************************************************/
hresult mv_sm_power_enterflow(sm_power_flow flow);

/*******************************************************************************
* Function Name: mv_sm_power_enterflow_bysmstate
****************************************************************************//**
*
* Enters a power flow based on the current system state.
*
* \param func
* The name of the calling function for logging purposes.	
*
* \return
* Result of the operation.
*******************************************************************************/
hresult mv_sm_power_enterflow_bysmstate(const char* func);

/*******************************************************************************
* Function Name: mv_sm_power_setwakeupsource
****************************************************************************//**
*
* Sets the wake-up source.
*
* \param ws
* The wake-up source type.
*
* \return
* Result of the operation.
*******************************************************************************/
hresult mv_sm_power_setwakeupsource(int32_t ws);

/*******************************************************************************
* Function Name: signal_wakeup_from_isr
****************************************************************************//**
*
* Records a wakeup event from ISR context and immediately unblocks the GPIO
* wakeup task to process it. Must be called only from interrupt context.
*
* \param source
* The wake-up source that triggered the interrupt.
*/
void signal_wakeup_from_isr(mv_sm_wakeup_source_t source);

/*******************************************************************************
* Function Name: mv_sm_power_setwakeuppayload
****************************************************************************//**
*
* Sets the payload for the wake-up source.
*
* \param value
* The payload value.
*******************************************************************************/
void mv_sm_power_setwakeuppayload(uint32_t value);


#endif
