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

//****************************** Include files *********************************

#include <stdio.h>
#include <assert.h>
#include "syna_system_init.h"
#include "assert.h"
#include "FreeRTOS.h"
#include "task.h"
#include "board.h"
#include "logger.h"
#include "syna_system_init.h"
#include "syna_version.h"
#include "emmc_sample_app.h"
#include "hw_init.h"
#include "fw_tasks.h"

//*************************** Macro declarations ****************************


//*************************** Variable declarations ****************************

#if REMOVE_SEMIHOSTING_USAGE
    __asm(".global __use_no_semihosting\n\t");
#endif

#if !defined(__ARMCC_VERSION)
    __attribute__((cmse_nonsecure_entry))
    void dummy_veneer(void) {
    }
#endif

//**************************** Function definitions ****************************

#if DISABLE_SCATTER_LOADING
    void $sub$$__scatterload(void) {}
#endif

#define UC_MANAGER_TASK_PRIORITY	(tskIDLE_PRIORITY + 1)
#define DEFAULT_STACK_DEPTH     2048

/*************************** Variable Definitions *****************************/

StackType_t  emmc_sample_app_stack[DEFAULT_STACK_DEPTH];
StaticTask_t emmc_sample_app_taskdef;

int main(void)
{

    /* Initialize system */
    syna_system_init();

    /* Configure board peripherals. */
    board_init();

    /* Initialize runtime logger from centralized service setup. */
    syna_logger_init();

    /* Print Hash */
    syna_hash();

    /* Run DMA sample application. */
    xTaskCreateStatic((void*)emmc_sample_app_main,       /* Task function */
                        "eMMC Sample APP",               /* Task name (for debugging) */
                        DEFAULT_STACK_DEPTH,            /* Stack depth (in words) */
                        NULL,                           /* Task parameter */
                        UC_MANAGER_TASK_PRIORITY,       /* Task priority */
                        emmc_sample_app_stack,           /* Stack buffer */
                        &emmc_sample_app_taskdef         /* Task control block (TCB) */
                    );
    /* Schedules idle and user tasks */
    vTaskStartScheduler();

    /* Should never reach here, ensures control never returns */
    assert(0);

    return 0;
}
