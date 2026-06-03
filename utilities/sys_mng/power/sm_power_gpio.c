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
 * \file    sm_power_gpio.c
 *
 * \brief   This file contains functions for GPIO-based wake-up in the system manager.
 *
 */
/*******************************************************************************
*                              Include files
*******************************************************************************/
#include "FreeRTOS.h"
#include "task.h"
#include "timers.h"
#include "semphr.h"
#include "sm_type.h"
#include "sm_state.h"
#include "sm_common.h"
#include "sm_rt_module.h"
#include "gpio.h"
#include "logger.h"
#include "sm_power.h"
#include <limits.h>

#define GPIO_STACK_SIZE  ((uint16_t) 512)

/*****************************************************************************
*                             Variable definitions
******************************************************************************/
/** Handle to the GPIO wakeup task, used for direct-to-task notifications from ISR. */
static TaskHandle_t gpio_wake_task_handle = NULL;

/**
 * \brief   Records a wakeup event from ISR context and immediately unblocks
 *          the gpio wakeup task to process it with minimal latency.
 *
 *          The source is encoded as a set bit (1 << source) in the task
 *          notification value so the task can read all pending sources in a
 *          single atomic operation, with no separate status table needed.
 *
 * \param   source  The wakeup source that triggered the interrupt.
 */
void signal_wakeup_from_isr(mv_sm_wakeup_source_t source)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (gpio_wake_task_handle != NULL) {
        xTaskNotifyFromISR(gpio_wake_task_handle, 1UL << source,
                           eSetBits, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

/******************************************************************************
*                             Function definitions
******************************************************************************/
/**
 * \brief   Task that waits for a wakeup notification from an ISR and processes
 *          the pending wakeup sources with minimal latency.
 *
 * \param   para Unused parameter.
 */
static void gpio_wake_task(void *para)
{
    uint32_t wakeup_bits;

    while (1) {
        xTaskNotifyWait(0UL, ULONG_MAX, &wakeup_bits, portMAX_DELAY);
        LOG_DEBUG(LOG_MOD_SYSTEM, "GPIO wakeup : wakeup_bits=0x%08X\n", wakeup_bits);
        mv_soc_state_t state = mv_sm_get_boot_flag();
        if ((MV_SOC_STATE_ACTIVE_2_NORMALSTANDBY == state) ||
            (MV_SOC_STATE_ACTIVE_2_LOWPOWERSTANDBY == state) ||
            (MV_SOC_STATE_SUSPEND_REQUEST == state)) {

            if (wakeup_bits & ((1UL << MV_SM_WAKEUP_SOURCE_WIFI)   |
                                (1UL << MV_SM_WAKEUP_SOURCE_WOL)    |
                                (1UL << MV_SM_WAKEUP_SOURCE_BUTTON))) {
                set_wakeup_time();
                if (mv_sm_power_enterflow_bysmstate(__func__) == S_OK) {
                    if (wakeup_bits & (1UL << MV_SM_WAKEUP_SOURCE_WIFI)) {
                        mv_sm_power_setwakeupsource(MV_SM_WAKEUP_SOURCE_WIFI);
                    }
                    if (wakeup_bits & (1UL << MV_SM_WAKEUP_SOURCE_WOL)) {
                        mv_sm_power_setwakeupsource(MV_SM_WAKEUP_SOURCE_WOL);
                    }
                    if (wakeup_bits & (1UL << MV_SM_WAKEUP_SOURCE_BUTTON)) {
                        mv_sm_power_setwakeupsource(MV_SM_WAKEUP_SOURCE_BUTTON);
                    }
                }
            } else {
                LOG_DEBUG(LOG_MOD_SYSTEM, "GPIO wakeup source 0x%08X is not expected in state 0x%08X\n",
                         wakeup_bits, state);
            }
        } else {
            LOG_DEBUG(LOG_MOD_SYSTEM, "System is not in a low power state (state=0x%08X), ignoring GPIO wakeup\n", state);
        }
    }
}

/**
 * \brief   Creates the GPIO wake-up task.
 */
static void __attribute__((used)) create_gpio_wake_task(void)
{
    xTaskCreate(gpio_wake_task, "gpio_wake", GPIO_STACK_SIZE, NULL,
        TASK_PRIORITY_1, &gpio_wake_task_handle);
}

DECLARE_RT_MODULE(
    power_gpio,
    MV_SM_ID_GPIO,
    NULL,
    create_gpio_wake_task,
    NULL,
    NULL
);
