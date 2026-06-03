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
 * \file    sm_power_op.c
 *
 * \brief   This file contains API and local functions for power operations in the system manager.
 *
 */
/*******************************************************************************
*                              Include files
*******************************************************************************/
#include "sm_type.h"
#include "sm_io.h"
#include "global.h"
#include "sm_common.h"
#include "timer.h"
#include "logger.h"
#include "sm_power.h"
#include "cpu_wrp.h"
#include "global.h"
#include "dhl_lib.h"
#include "io_expander.h"
#include "sm_state.h"
#include "board.h"

/******************************************************************************
*                             Function definitions
******************************************************************************/


/**
 * \brief   Asserts the SoC (puts it into a low power or reset state).
 *
 * \return  S_OK on success.
 */
int32_t soc_assert(void)
{

    return S_OK;
}

/**
 * \brief   Deasserts the SoC (brings it out of low power or reset state).
 *
 * \return  S_OK on success.
 */
int32_t soc_deassert(void)
{

    return S_OK;
}

/**
 * \brief   Asserts peripherals (powers them down or puts them in low power mode).
 *
 * \return  S_OK on success.
 */
int32_t peripheral_assert(void)
{
    int32_t ret = S_OK;

    /* power down DDR */
    if (mv_sm_get_boot_flag() == MV_SOC_STATE_ACTIVE_2_NORMALSTANDBY ||
        mv_sm_get_boot_flag() == MV_SOC_STATE_ACTIVE_2_LOWPOWERSTANDBY) {
        ret = sys_ddr_power_down();
    }

    if (mv_get_vcore_state() == MV_VCORE_KEEP_ALIVE)
        asoc_chip_ctrl_poweroff();

    board_peripheral_assert();
    return S_OK;
}

/**
 * \brief   Deasserts peripherals (powers them up or brings them out of low power mode).
 *
 * \return  S_OK on success.
 */
int32_t peripheral_deassert(void)
{
    board_peripheral_deassert();
    return S_OK;
}

/**
 * \brief   Powers on the SoC.
 *
 * \return  S_OK on success.
 */
int32_t mv_sm_power_socpoweron(void)
{
    board_soc_poweron();
    if((mv_sm_get_boot_flag() != MV_SOC_STATE_SUSPEND_2_ACTIVE)) {
        if (mv_get_vcore_state() == MV_VCORE_KEEP_ALIVE) {
            asoc_chip_ctrl_poweron();
            sys_ddr_power_up();
        }
    }
    return S_OK;
}

/**
 * \brief   Powers off the SoC.
 *
 * \return  S_OK on success.
 */
int32_t mv_sm_power_socpoweroff(void)
{
    /* power off VCORE only for suspend/resume, during poweroff keep vcore perif's ON for MCU Display */
    if(mv_sm_get_boot_flag() == MV_SOC_STATE_SUSPEND_REQUEST) {
        sys_ddr_suspend();
        peripheral_assert();
        board_soc_poweroff();
    } else {
        peripheral_assert();
        if (mv_get_vcore_state() != MV_VCORE_KEEP_ALIVE)
            board_soc_poweroff();
    }

    return S_OK;
}

/**
 * \brief   Checks the power status of the SoC.
 *
 * \return  S_OK indicating the status (currently always S_OK).
 */
int32_t mv_sm_power_soc_power_status(void)
{
    /* if there is any hardware/register through which we can
        check the power status of soc
        return board_soc_power_status(); */
    return S_OK;
}
