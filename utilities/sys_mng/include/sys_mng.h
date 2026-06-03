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

/*
 * @file sys_mng.h
 *
 * @brief System manager
 */
#ifndef __SYS_MNG_H__
#define __SYS_MNG_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "sm_rt_module.h"
#include "FreeRTOS.h"
#include "task.h"

/*******************************************************************************
*                               Macro definitions
*******************************************************************************/
/* Used to define all tasks stack depth */
#define DEFAULT_TASK_STACK_DEPTH           1024
#define SYS_MNG_STACK_DEPTH                (DEFAULT_TASK_STACK_DEPTH * 3)

#define IDLE_TASK_PRIORITY                 (tskIDLE_PRIORITY)
#define SYS_MNG_TASK_PRIORITY              (tskIDLE_PRIORITY + 1)

/*******************************************************************************
* Function Name: sys_mng_task_create
****************************************************************************//**
*
* Creates system management tasks for registered RT modules.
*******************************************************************************/
void sys_mng_task_create(void);

/*******************************************************************************
* Function Name: warm_bootup
****************************************************************************//**
*
* Performs warm bootup sequence.
*******************************************************************************/
void warm_bootup(void);

#ifdef __cplusplus
}
#endif
#endif /* __SYS_MNG_H__ */
