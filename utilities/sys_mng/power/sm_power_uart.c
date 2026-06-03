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
 * \file    sm_power_uart.c
 *
 * \brief   This file contains functions for UART-based wake-up in the system manager.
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
#include "uart.h"
#include "logger.h"
#include "sm_power.h"

#define UART_STACK_SIZE  ((uint16_t) 512)

/******************************************************************************
*                             Variable definitions
******************************************************************************/

static TaskHandle_t uart_task_handle;
static char uart_rx_buf[1];

static void uart_flush_rx(uart_instance_en id)
{
    uart_abort_get(id);

    while (uart_get_num_in_rx_fifo(id) > 0U) {
        (void)uart_get_char(id);
    }

    uart_rx_buf[0] = '\0';

    if (uart_task_handle != NULL) {
        (void)ulTaskNotifyTake(pdTRUE, 0);
    }
}

/******************************************************************************
*                             Function definitions
******************************************************************************/
/**
 * \brief   UART RX callback invoked by the UART driver ISR when a byte is received.
 *          Notifies uart_wake_task to process the character.
 */
static void uart_rx_callback(uint32_t event_mask, void *user_data)
{
    (void)event_mask;
    (void)user_data;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    if (uart_task_handle != NULL) {
        vTaskNotifyGiveFromISR(uart_task_handle, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

/**
 * \brief   Arms the UART receive for one byte, then blocks until the ISR callback
 *          delivers the byte via task notification.
 *
 * \return  0 if no signal, 1 for wake-up ('W', 'w', ' '), 2 for power status ('P', 'p').
 */
static int UART_receive_wake_up_signal(void)
{
    uint32_t received_chars = 0;
    uart_get_config_t get_config = {
        .get_buff  = uart_rx_buf,
        .num       = 1,
        .callback  = uart_rx_callback,
        .user_data = NULL,
    };

    uart_flush_rx(UART0);

    /* Arm the receive — the UART driver will call uart_rx_callback on byte arrival */
    uart_get_non_blocking(UART0, &get_config, &received_chars);
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    char received_char = uart_rx_buf[0];

    if ((received_char == 'W') || (received_char == 'w') || (received_char == ' '))
        return 1;
    if ((received_char == 'P') || (received_char == 'p'))
        return 2;
    return 0;
}

/**
 * \brief   Task that monitors UART for wake-up signals during standby/suspend states.
 *          Uses interrupt-driven notification; vTaskDelay(1000) is intentional to
 *          confirm that wakeup latency is independent of this polling interval.
 *
 * \param   para Unused parameter.
 */
static void uart_wake_task(void *para)
{
    mv_soc_state_t state;
    int32_t val;

    uart_task_handle = xTaskGetCurrentTaskHandle();

    while (1) {
        state = mv_sm_get_boot_flag();
        if ((MV_SOC_STATE_ACTIVE_2_NORMALSTANDBY == state) ||
            (MV_SOC_STATE_ACTIVE_2_LOWPOWERSTANDBY == state) ||
            (MV_SOC_STATE_SUSPEND_REQUEST == state)) {

            val = UART_receive_wake_up_signal();
            if (val == 1) {
                set_wakeup_time();
                if (mv_sm_power_enterflow_bysmstate(__func__) == S_OK) {
                    mv_sm_power_setwakeupsource(MV_SM_WAKEUP_SOURCE_WOL);
                }
            } else if (val == 2) {
                board_power_status();
            }
        }
        vTaskDelay(1000);
    }
}

static void disable_uart_wakeup(void)
{
    uart_abort_get(UART0); /* Abort any ongoing UART receive operation to release the receiver */
}

static int power_uart_process_msg(void *data, int len)
{
    uint32_t *msg = (uint32_t*)data;
    int ret;
 
    if (msg[0] == MV_SM_ID_POWER) {
        switch(msg[1]) {
            case FLOW_LOWPOWERSTANDBY_2_ACTIVE:
            case FLOW_NORMALSTANDBY_2_ACTIVE:
            case FLOW_SUSPEND_2_ACTIVE:
                if(msg[2] == STA_ENTERFLOW) {
                    disable_uart_wakeup(); 
                }
            break;
            default:
                break;
	    }
    }

    return S_OK;
}   

/**
 * \brief   Creates the UART wake-up task.
 */
static void __attribute__((used)) create_uart_wake_task(void)
{
    xTaskCreate(uart_wake_task, "uart_wake", UART_STACK_SIZE, NULL,
        TASK_PRIORITY_1, NULL);
}

DECLARE_RT_MODULE(
    power_uart,
    MV_SM_ID_UART,
    NULL,
    create_uart_wake_task,
    NULL,
    power_uart_process_msg
);
