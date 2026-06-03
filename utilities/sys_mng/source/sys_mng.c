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
 * @file    sys_mng.c
 *
 * @brief    System manager framework implementation
 */

/*******************************************************************************
*                              Include files
*******************************************************************************/
#include "syna_device.h"
#include "sm_rt_module.h"
#include "sys_mng.h"
#if CONFIG_APP_SYSTEM_MANAGER_ENABLED
#include "process_bootsource.h"
#endif /* CONFIG_APP_SYSTEM_MANAGER_ENABLED */
#include "sm_state.h"
#include "logger.h"
#include "sm_type.h"
#include "sm_common.h"
#include "sm_power.h"
#include "stdbool.h"
#include "gpio.h"
#include "dev_common.h"
#include "pinmux.h"
#include "io_expander.h"
#include "sm_ipc.h"
#include "dhl_lib.h"
#include "secure_definition.h"
#include "seclib/seclib.h"

/*****************************************************************************
*                             Variable definitions
******************************************************************************/
StackType_t  xStackSysMng[SYS_MNG_STACK_DEPTH];
StaticTask_t xTaskBufferSysMng;

/******************************************************************************
*                             Function definitions
******************************************************************************/

static int32_t g_resume_trigger_time = 0;
void set_wakeup_time(void)
{
    g_resume_trigger_time = xTaskGetTickCount();
}

int32_t get_resume_ms()
{
    int32_t resume_time = 0;
    resume_time = xTaskGetTickCount() - g_resume_trigger_time;
    return resume_time;
}
/**
 * \brief Performs warm bootup sequence.
 */
void warm_bootup(void)
{
    int32_t ret_code;
    ddr_config_t ddr_config = {};

    LOG_INFO(LOG_MOD_SYSTEM,"warm bootup entry...\n");
    set_secure_attributes();

    DDR_INIT_CONFIG(&ddr_config, CONFIG_DDR_TYPE, false);
    if (sys_ddr_init(&ddr_config) != 0) {
        LOG_ERROR(LOG_MOD_SYSTEM, "DDR cold init failed\n");
        return;
    }

    asoc_init_clock();
    handle_cold_boot();
    SmIpcInit();
}

/**
 * \brief Resumes the system from suspend state.
 */
void resume_from_suspend(void)
{
    int32_t rc = 0;
    ddr_config_t ddr_config = {};
    /* re-configure secure attributes */
    set_secure_attributes();
    asoc_init_clock();

    DDR_INIT_CONFIG(&ddr_config, CONFIG_DDR_TYPE, true);
    if (sys_ddr_init(&ddr_config) != 0) {
        LOG_ERROR(LOG_MOD_SYSTEM, "DDR warm init failed\n");
        return;
    }

    rc = sec_lib_hold_release_acpu();
    if(rc != 0) {
        LOG_ERROR(LOG_MOD_SYSTEM,"resume ACPU failed\n");
        return;
    }
    LOG_DEBUG(LOG_MOD_SYSTEM,"Resume Time %dms\n", get_resume_ms());
    SmIpcInit();

}

/**
 * \brief Processes system management messages.
 * \param data Pointer to the message data.
 * \param len Length of the data.
 * \return S_OK on success.
 */
static int sys_mng_process_msg(void *data, int len)
{
    uint32_t *msg = (uint32_t*)data;
    int ret;

    if (msg[0] == MV_SM_ID_POWER) {
        switch(msg[1]) {
        case FLOW_LOWPOWERSTANDBY_2_ACTIVE:
        case FLOW_NORMALSTANDBY_2_ACTIVE:
            if(msg[2] == STA_ENTERFLOW) {
                disable_gpio_wakeup();
            }
            if (msg[2] == STA_LEAVEFLOW) {
                warm_bootup();
            }
            break;
        case FLOW_SUSPEND_2_ACTIVE:
            if(msg[2] == STA_ENTERFLOW) {
                disable_gpio_wakeup();
            }
            if (msg[2] == STA_LEAVEFLOW) {
                resume_from_suspend();
            }
            break;
        case FLOW_ACTIVE_2_SUSPEND:
            if(msg[2] == STA_ENTERFLOW) {
                enable_gpio_wakeup();
            }
            break;
        case FLOW_ACTIVE_2_LOWPOWERSTANDBY:
	    case FLOW_ACTIVE_2_NORMALSTANDBY:
            if(msg[2] == STA_ENTERFLOW) {
                enable_gpio_wakeup();
            }
            break;
        default:
            break;
        }
    }
    return S_OK;
}

/**
 * \brief System manager task function.
 * \param pvParameters Task parameters (unused).
 */
void vTask_SysMng(void *pvParameters)
{

#if 1
    asoc_chip_ctrl_store();
    if (handle_cold_boot()) {
        LOG_ERROR(LOG_MOD_SYSTEM, "Failed to handle cold boot...\n");
        while (1);
    }
#else
    uint32_t msg[2];

    msg[0] = MV_SM_POWER_STANDBY_REQUEST;
    msg[1] = 0;
    vTaskDelay(pdMS_TO_TICKS(500));
    MV_SM_Send_Msg(BROADCAST_MSG, (unsigned char *)&msg, sizeof(msg));
#endif

    while(1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/**
 * @brief    create system manager task
 */
void __attribute__((used)) sys_mng_task(void)
{
    TaskHandle_t handle;

    handle = xTaskCreateStatic(
                    vTask_SysMng,
                    "SysMng",
                    SYS_MNG_STACK_DEPTH,     /* Stack depth (in words) */
                    NULL,                          /* Task parameter */
                    SYS_MNG_TASK_PRIORITY,      /* Task priority */
                    xStackSysMng,                   /* Stack buffer */
                    &xTaskBufferSysMng              /* Task control block (TCB) */
                  );

}

DECLARE_RT_MODULE(sys_mng, MV_SM_ID_SYS, NULL, sys_mng_task, NULL, sys_mng_process_msg);
