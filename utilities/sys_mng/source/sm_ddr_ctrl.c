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
 * \file    sm_ddr_ctrl.c
 *
 * \brief   This file contains API and local functions for DDR control in the system manager.
 *
 */
/*******************************************************************************
*                              Include files
*******************************************************************************/
#include "sm_type.h"
#include "sm_common.h"
#include "sm_power.h"
#include "timer.h"
#include "logger.h"
#include "sm_rt_module.h"
#include "board.h"

/******************************************************************************
*                             Function definitions
******************************************************************************/

/**
 * \brief Controls the DDR power mode.
 * \param mode The SDRAM power mode to set.
 * \return S_OK on success.
 */
static int32_t mv_sm_ddr_ctrl(sdram_pwr_mode mode)
{
    int32_t ret = S_OK;

    switch (mode) {
        case SDRAM_PWR_ON:
            board_sdram_poweron();
            break;
        case SDRAM_PWR_OFF:
            board_sdram_poweroff();
            break;
        case SDRAM_PWR_REFRESH:
            board_sdram_refresh();
            break;
        default:
            break;
    }

    return ret;
}

/**
 * \brief Processes internal DDR control messages.
 * \param data Pointer to the message data.
 * \param len Length of the data.
 * \return S_OK on success.
 */
static int mv_sm_process_internal_ddr_ctrl_msg(void * data, int len)
{
    uint32_t *msg = (uint32_t*)data;

    if(msg[0] == MV_SM_ID_POWER) {
        switch(msg[1]) {
        case FLOW_COLD_2_LOWPOWERSTANDBY:
        case FLOW_ACTIVE_2_LOWPOWERSTANDBY:
        case FLOW_ACTIVE_2_NORMALSTANDBY:
            if(msg[2] == STA_LEAVEFLOW)
                mv_sm_ddr_ctrl(SDRAM_PWR_OFF);
            break;
        case FLOW_ACTIVE_2_SUSPEND:
            if(msg[2] == STA_LEAVEFLOW)
                mv_sm_ddr_ctrl(SDRAM_PWR_REFRESH);
            break;
        case FLOW_LOWPOWERSTANDBY_2_ACTIVE:
        case FLOW_NORMALSTANDBY_2_ACTIVE:
        case FLOW_SUSPEND_2_ACTIVE:
            if(msg[2] == STA_ENTERFLOW)
                mv_sm_ddr_ctrl(SDRAM_PWR_ON);
            break;
        default:
            break;
        }
    }
    return S_OK;
}

DECLARE_RT_MODULE(
    ddrctl,
    MV_SM_ID_DDR,
    NULL,
    NULL,
    NULL,
    mv_sm_process_internal_ddr_ctrl_msg
);
