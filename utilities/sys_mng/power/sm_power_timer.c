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
 * \file    sm_power_timer.c
 *
 * \brief   This file contains API and local functions for power timers in the system manager.
 *
 */
/*******************************************************************************
*                              Include files
*******************************************************************************/
#include "FreeRTOS.h"
#include "task.h"
#include <limits.h>
#include "sm_type.h"
#include "global.h"
#include "sm_common.h"
#include "sm_comm.h"
#include "sm_state.h"
#include "timer.h"
#include "sl2610_clk.h"
#include "logger.h"
#include "sm_power.h"
#include "sm_rt_module.h"
#include "timers.h"


/*****************************************************************************
*                             Variable definitions
******************************************************************************/
static int32_t wmdn_timer_enable = 0, wmup_timer_enable = 0;
static uint32_t wmdn_timer_begin, wmup_timer_begin;
static int32_t wmdn_timer_interval, wmup_timer_interval;
static TimerHandle_t wmup_Timer = NULL;
static TimerHandle_t wmdn_Timer = NULL;
static int32_t wmup_Timer_id = -1;
static int32_t wmdn_Timer_id = -1;
static volatile int32_t wmup_timeout_pending = 0;
static int32_t wakeup_time = INT_MAX;

/******************************************************************************
*                             Function definitions
******************************************************************************/

/**
 * \brief Callback function for the wake-up timer timeout.
 * \param xTimer The timer handle.
 */
static void wakeup_timer( TimerHandle_t xTimer )
{
	int32_t state = mv_sm_get_state();

	/* delete the timer */
    if(wmup_Timer) {
        if(xTimerDelete(wmup_Timer, 0) == pdFAIL) {
            LOG_ERROR(LOG_MOD_SYSTEM,"can't delete the wake up timer\n");
        } else {
            wmup_Timer = NULL;
        }
    } 
    if (wmup_Timer_id >= 0) {
        if (timer_stop((uint32_t)wmup_Timer_id) != TIMER_NO_ERROR) {
             LOG_ERROR(LOG_MOD_SYSTEM,"wake up timer can't be stopped!\n");
        } 
    } else {
        LOG_DEBUG(LOG_MOD_SYSTEM,"no wake up timer to be stopped!\n");
    }   

	/* clear the flags */
	wmup_timer_enable = 0;
	wmup_timer_interval = 0;

	/* if system is already up, ignore it */
	if (state == MV_SM_STATE_ACTIVE) {
		int32_t tmp = 0;
		LOG_DEBUG(LOG_MOD_SYSTEM, "system is in ACTIVE state so send out msg!!");
		sm_send_msg(MV_SM_ID_POWER, (unsigned char*)(&tmp), sizeof(tmp));
		return;
	}
    set_wakeup_time();
	/* set wake up source and go to wake up flow */
	mv_sm_power_setwakeupsource(MV_SM_WAKEUP_SOURCE_TIMER);
	mv_sm_power_enterflow_bysmstate(__func__);
}

void disable_timer_interrupts(void)
{
    /* Disable the slow clock timer interrupt to prevent it from waking up the system */
    NVIC_DisableIRQ(SLOWCLK_TIMER_IRQn);

    /* delete the timer */
    if(wmup_Timer) {
        if(xTimerDelete(wmup_Timer, 0) == pdFAIL) {
            LOG_ERROR(LOG_MOD_SYSTEM,"can't delete the wake up timer\n");
        } else {
            wmup_Timer = NULL;
        }
    } 
    
    if (wmup_Timer_id >= 0) {
        if (timer_stop((uint32_t)wmup_Timer_id) != TIMER_NO_ERROR) {
             LOG_INFO(LOG_MOD_SYSTEM,"wake up timer can't be stopped!\n");
        } 
    } else {
        LOG_DEBUG(LOG_MOD_SYSTEM,"no wake up timer to be stopped!\n");
    }   
    	/* clear the flags */
	wmup_timer_enable = 0;
	wmup_timer_interval = 0;
}
/**
 * \brief Sets up or cancels the power-up timer.
 * \param msg Timer interval in seconds (0 to cancel).
 * \return S_OK on success, S_FALSE on failure.
 */
int32_t sm_setup_power_up_timer(int32_t msg, bool aon_timer)
{
    int32_t rc;

    if(aon_timer) {
        rc = timer_init();

        if (rc != TIMER_NO_ERROR) {
            LOG_ERROR(LOG_MOD_SYSTEM, "timer init failed: %d\n", rc);
            return S_FALSE;
        }

    }
    if ((msg == 0) && wmup_timer_enable) {
        if(wmup_Timer) {
            if(xTimerDelete(wmup_Timer, 0) == pdFAIL) {
                LOG_ERROR(LOG_MOD_SYSTEM,"wake up timer can't be stopped!\n");
                return S_FALSE;
            }
            wmup_Timer = NULL;
            wmup_timer_enable = 0;
            wmup_timer_begin = 0;
            wmup_timer_interval = 0;
        }
        if (wmup_Timer_id >= 0) {
            if (timer_stop((uint32_t)wmup_Timer_id) != TIMER_NO_ERROR) {
                 LOG_ERROR(LOG_MOD_SYSTEM,"wake up timer can't be stopped!\n");
                 return S_FALSE;
             }
            wmup_timer_enable = 0;
            wmup_timer_begin = 0;
            wmup_timer_interval = 0;
         }
    } else if (0 != msg) {
        if(wmup_timer_enable == 0 && !aon_timer) {
            wmup_timer_enable = 1;
            wmup_timer_begin = xTaskGetTickCount();
            wmup_timer_interval = msg * 1000; // s -> ms
            wmup_Timer = xTimerCreate("wmupTimer",
                                        pdMS_TO_TICKS(wmup_timer_interval),
                                        pdFALSE,
                                        0,
                                        wakeup_timer);
            if(wmup_Timer == NULL) {
                LOG_ERROR(LOG_MOD_SYSTEM, "xTimerCreate failed\n");
                wmup_timer_enable = 0;
                return S_FALSE;
            }

            if(xTimerStart(wmup_Timer, 0) == pdFAIL) {
                LOG_ERROR(LOG_MOD_SYSTEM,"wake up timer can't be start!\n");
                wmup_timer_enable = 0;
                wmup_timer_begin = 0;
                wmup_timer_interval = 0;
                return S_FALSE;
            }
        } else if (wmup_timer_enable == 0 && aon_timer) {
            wmup_timer_enable = 1;
            rc = timer_start_us_slowclk((uint32_t)msg * 1000000U, wakeup_timer, &wmup_Timer_id, TIMER_MODE_ONE_SHOT);
            if (rc != TIMER_NO_ERROR) {
                LOG_ERROR(LOG_MOD_SYSTEM,"wake up timer can't be start! rc=%d\n", rc);
                wmup_timer_enable = 0;
                wmup_timer_begin = 0;
                wmup_timer_interval = 0;
                return S_FALSE;
            }
        } else {
            /* FIXME: if a timer was already setup, what's the strategy */
        }
    }
    return S_OK;
}

/**
 * \brief Gets the remaining time for the warm-up timer.
 * \return Remaining time in seconds.
 */
int32_t sm_get_warmup_remain_time(void)
{
    int32_t remain_time = 0;
    remain_time = xTaskGetTickCount() - wmup_timer_begin;
    remain_time = wmup_timer_interval - remain_time;
    remain_time /= 1000;
    return remain_time;
}

/**
 * \brief Callback function for the power-down timer timeout.
 * \param xTimer The timer handle.
 */
static void powerdown_timer( TimerHandle_t xTimer )
{
    int32_t state = mv_sm_get_state();
    uint32_t cur;
    uint32_t uiKey;

    cur = xTaskGetTickCount();
    wmdn_timer_enable = 0;
    wmdn_timer_begin = 0;
    wmdn_timer_interval = 0;

    LOG_DEBUG(LOG_MOD_SYSTEM,"power down time out. time begin is %d, interval is %d current is %d\n",
            wmdn_timer_begin, wmdn_timer_interval, cur);

    if (xTimerDelete(wmdn_Timer, 0) == pdFAIL) {
        LOG_ERROR(LOG_MOD_SYSTEM,"can't delete the wake up timer\n");
    } else {
        wmdn_Timer = NULL;
    }

    if(state == MV_SM_STATE_ACTIVE)    {
        /* TODO */
    } else {
        LOG_DEBUG(LOG_MOD_SYSTEM,"system is not in ACTIVE state so ignore powerdown!!");
    }
}

/**
 * \brief Sets up or cancels the power-down timer.
 * \param msg Timer interval in seconds (0 to cancel).
 * \return S_OK on success, S_FALSE on failure.
 */
int32_t sm_setup_power_down_timer(int32_t msg)
{
    if ((msg == 0) && wmdn_timer_enable) { // cancel the original timer
        if(wmdn_Timer) {
            if(xTimerDelete(wmdn_Timer, 0) == pdFAIL) {
                LOG_ERROR(LOG_MOD_SYSTEM,"wake up timer can't be stopped!\n");
                return S_FALSE;
            }
            wmdn_Timer = NULL;
            wmdn_timer_enable = 0;
            wmdn_timer_begin = 0;
            wmdn_timer_interval = 0;
        }
    } else if (0 != msg) {
        if(wmdn_timer_enable == 0) {
            wmdn_timer_enable = 1;
            wmdn_timer_begin = xTaskGetTickCount();
            wmdn_timer_interval = msg * 1000; // s -> ms
            wmdn_Timer = xTimerCreate("wmdnTimer",
                                        pdMS_TO_TICKS(wmdn_timer_interval),
                                        pdFALSE,
                                        0,
                                        powerdown_timer
                );
            if(xTimerStart(wmdn_Timer, 0) == pdFAIL) {
                LOG_ERROR(LOG_MOD_SYSTEM,"power down timer can't be start!\n");
                wmdn_timer_enable = 0;
                wmdn_timer_begin = 0;
                wmdn_timer_interval = 0;
                return S_FALSE;
            }
        } else {
            /* FIXME: if a timer was already setup, what's the strategy */
        }
    }
    return S_OK;
}

static int power_timer_process_msg(void *data, int len)
{
    uint32_t *msg = (uint32_t*)data;
    int ret;
 
    if (msg[0] == MV_SM_ID_POWER) {
        switch(msg[1]) {
            case FLOW_ACTIVE_2_SUSPEND:
            case FLOW_ACTIVE_2_LOWPOWERSTANDBY:
            case FLOW_ACTIVE_2_NORMALSTANDBY:
                if(msg[2] == STA_ENTERFLOW) {
                    if(wakeup_time != INT_MAX) {
                        sm_setup_power_up_timer(wakeup_time, true);
                    }
                }
            break;
            case FLOW_LOWPOWERSTANDBY_2_ACTIVE:
            case FLOW_NORMALSTANDBY_2_ACTIVE:
            case FLOW_SUSPEND_2_ACTIVE:
                if(msg[2] == STA_ENTERFLOW) {
                    disable_timer_interrupts();
                    wakeup_time = INT_MAX;
                }
            break;
            default:
                break;
	    }
    }

    return S_OK;
}  

static int power_timer_process_external_msg(void *data, int len)
{
    uint32_t *msg = (uint32_t *)data;

    if ((msg == NULL) || (len < (int)(sizeof(uint32_t) * 2U))) {
        return S_FALSE;
    }

    if (msg[0] == MV_SM_POWER_WARMUP_TIME) {
        wakeup_time = (int32_t)msg[1];
        LOG_INFO(LOG_MOD_SYSTEM, "wakeup time updated to %d seconds\n", wakeup_time);
    }

    return S_OK;
}

DECLARE_RT_MODULE(
    power_timer,
    MV_SM_ID_TIMER,
    NULL,
    NULL,
    power_timer_process_external_msg,
    power_timer_process_msg
);
