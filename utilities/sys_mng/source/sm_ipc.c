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
 * @file    sm_ipc.c
 * @brief   IPC Manager task for handling MB3 mailbox System Management commands
 */

/* ****************************** Include files ********************************* */
#include "sm_ipc.h"
#include "ipc.h"
#include "logger.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "sm_rt_module.h"
#include "sm_comm.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include "sm_type.h"
#include "sm_common.h"

/* --------------------------- Local configuration --------------------------- */
/* Task sizing/priority (moved from header) */
#ifndef DEFAULT_TASK_STACK_DEPTH
#define DEFAULT_TASK_STACK_DEPTH           1024
#endif

#ifndef SM_IPC_STACK_DEPTH
#define SM_IPC_STACK_DEPTH                 (DEFAULT_TASK_STACK_DEPTH * 1)
#endif

#ifndef SM_IPC_TASK_PRIORITY
#define SM_IPC_TASK_PRIORITY               (tskIDLE_PRIORITY + 1)
#endif

/* IPC instance selection for SM IPC (default to IPC0) */
#ifndef SM_IPC_INSTANCE
#define SM_IPC_INSTANCE IPC0
#endif

/* System Management Commands*/
#ifndef SM_SYSTEM_RESET
#define SM_SYSTEM_RESET                     0xAFF1500E
#endif
#ifndef SM_SYSTEM_OFF
#define SM_SYSTEM_OFF                       0xAFF2500D
#endif
#ifndef SM_SYSTEM_SUSPEND_POWEROFF
#define SM_SYSTEM_SUSPEND_POWEROFF          0xAFF3500C
#endif
#ifndef SM_SYSTEM_SUSPEND_WFI
#define SM_SYSTEM_SUSPEND_WFI               0xAFF4500B
#endif
#ifndef SM_SYSTEM_WARMUP
#define SM_SYSTEM_WARMUP                    0xAFF5500A
#endif

/**
 * Mailbox used for system management commands.
 * Adjust as needed per platform configuration.
 */
#ifndef SM_IPC_MAILBOX
#define SM_IPC_MAILBOX SOC_IPC_MBX3
#endif


/** ************************* Variable Definitions ****************************
 * Statically allocated FreeRTOS task resources for the SM IPC task.
 */
 static StackType_t  sm_ipc_stack[SM_IPC_STACK_DEPTH];
 static StaticTask_t sm_ipc_tcb;

/*************************** Function definitions *****************************/

/**
 * \brief Validate a system management command value.
 *
 * \param value Command value to validate.
 * \return true if the value represents a supported command, false otherwise.
 */
static bool is_valid_sm_command(uint32_t value)
{
    return (value == SM_SYSTEM_RESET ||
            value == SM_SYSTEM_OFF ||
            value == SM_SYSTEM_SUSPEND_POWEROFF ||
            value == SM_SYSTEM_SUSPEND_WFI ||
            value == SM_SYSTEM_WARMUP);
}

/**
 * \brief Broadcast a system management message
 *
 * \param iMsg Message to broadcast.
 */

static void sm_broadcast_sys_msg(uint32_t iMsg)
{
    uint32_t msg[2];

    msg[0] = iMsg;
    msg[0] = iMsg;

    MV_SM_Send_Msg(BROADCAST_MSG, (unsigned char *)&msg, sizeof(msg));
}

/**
 * \brief Process a validated system management command.
 *
 * Calls the corresponding weak hook for the command.
 *
 * \param cmd_value Validated command value.
 * \return          IPC_OK on success, IPC_ERROR_PARAMETER if unknown command.
 */
static ipc_status_en process_sm_command(uint32_t cmd_value)
{
    ipc_status_en rc = IPC_OK;

    switch (cmd_value) {
        case SM_SYSTEM_RESET:
            LOG_INFO(LOG_MOD_SYSTEM, "[IPC_MNG] Action: System Reset Requested\n");
            sm_broadcast_sys_msg(MV_SM_POWER_SYS_RESET);
            break;
        case SM_SYSTEM_OFF:
            LOG_INFO(LOG_MOD_SYSTEM, "[IPC_MNG] Action: System Power Off Requested\n");
            sm_broadcast_sys_msg(MV_SM_POWER_STANDBY_REQUEST);
            break;
        case SM_SYSTEM_SUSPEND_POWEROFF:
            LOG_INFO(LOG_MOD_SYSTEM, "[IPC_MNG] Action: System Suspend Poweroff Requested\n");
            sm_broadcast_sys_msg(MV_SM_POWER_SUSPEND_REQUEST);
            break;
        case SM_SYSTEM_SUSPEND_WFI:
            LOG_INFO(LOG_MOD_SYSTEM, "[IPC_MNG] Action: System Suspend WFI (SL1620 mode)\n");
            break;
        case SM_SYSTEM_WARMUP:
            LOG_INFO(LOG_MOD_SYSTEM, "[IPC_MNG] Action: System Warmup Requested\n");
            break;
        default:
            LOG_INFO(LOG_MOD_SYSTEM, "[IPC_MNG] Warning: Unknown command received\n");
            break;
    }

    return rc;
}

/* *************************** Interrupt Callback ******************************* */
static void sm_ipc_interrupt_callback(ipc_instance_en id, ipc_mailbox_en mailbox, uint32_t status, void *user_data)
{
    (void)mailbox;
    (void)status;
    (void)user_data;

    uint32_t value = 0;
    ipc_status_en st = ipc_read_mailbox(id, SM_IPC_MAILBOX, &value);
    if (st != IPC_OK) {
        LOG_INFO(LOG_MOD_SYSTEM, "[sm_ipc] ERROR: read mailbox failed: %d\n", st);
        return;
    }
    bool valid = is_valid_sm_command(value);

    if (valid) {
        ipc_status_en rc = process_sm_command(value);
        if (rc != IPC_OK) {
            LOG_INFO(LOG_MOD_SYSTEM, "[sm_ipc] ERROR: process command failed: %d\n", rc);
        }
    } else {
        LOG_INFO(LOG_MOD_SYSTEM, "[sm_ipc] invalid command received: 0x%08X\n", value);
    }
}


void SmIpcInit(void)
{
    ipc_status_en ipc_status;

    ipc_status = ipc_init(SM_IPC_INSTANCE);
    if (ipc_status != IPC_OK) {
        LOG_INFO(LOG_MOD_SYSTEM, "[sm_ipc] ERROR: IPC initialization failed: %d\n", ipc_status);
        vTaskDelete(NULL);
        return;
    }

    ipc_status = ipc_register_mailbox_callback(SM_IPC_INSTANCE, SM_IPC_MAILBOX, sm_ipc_interrupt_callback, NULL);
    if (ipc_status != IPC_OK) {
        LOG_INFO(LOG_MOD_SYSTEM, "[sm_ipc] ERROR: failed to register mailbox callback: %d\n", ipc_status);
        vTaskDelete(NULL);
        return;
    }

    ipc_enable_mailbox_interrupt(SM_IPC_INSTANCE, SM_IPC_MAILBOX, IPC_INTR_WRITE);
    ipc_status = ipc_mailbox_irq_en(SM_IPC_INSTANCE ,SM_IPC_MAILBOX, true);
    if (ipc_status != IPC_OK) {
        LOG_INFO(LOG_MOD_SYSTEM, "[sm_ipc] ERROR: failed to enable mailbox IRQ: %d\n", ipc_status);
        vTaskDelete(NULL);
        return;
     }

}

/* *************************** Main Task Function ******************************** */
void vSmIpcTask(void *pvParameters)
{
    (void)pvParameters;
    SmIpcInit();
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void __attribute__((used)) sm_ipc_task(void)
{
    TaskHandle_t handle;

    handle = xTaskCreateStatic(
                    vSmIpcTask,
                    "IPC_Mng",
                    SM_IPC_STACK_DEPTH,     /* Stack depth (in words) */
                    NULL,                          /* Task parameter */
                    SM_IPC_TASK_PRIORITY,      /* Task priority */
                    sm_ipc_stack,                   /* Stack buffer */
                    &sm_ipc_tcb              /* Task control block (TCB) */
                  );

}

DECLARE_RT_MODULE(sm_ipc, MV_SM_ID_IPC, NULL, sm_ipc_task, NULL, NULL);
