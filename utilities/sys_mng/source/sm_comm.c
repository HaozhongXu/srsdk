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
 * \file    sm_comm.c
 *
 * \brief   This file contains API and local functions for communication and message handling
 * in the system manager.
 *
 */
/*******************************************************************************
*                              Include files
*******************************************************************************/
#include "FreeRTOS.h"
#include "task.h"
#include "sm_type.h"
#include "sm_common.h"
#include "sm_io.h"
#include "sm_rt_module.h"
#include "logger.h"

/* Used to define all tasks stack depth */
#define DEFAULT_TASK_STACK_DEPTH     1024
#define SYS_COMM_STACK_DEPTH         (DEFAULT_TASK_STACK_DEPTH * 1)

#define IDLE_TASK_PRIORITY           (tskIDLE_PRIORITY)
#define SYS_COMM_TASK_PRIORITY       (tskIDLE_PRIORITY + 1)

#define SM_RECV_Q_CNT 2

/*****************************************************************************
*                             Variable definitions
******************************************************************************/
StackType_t  xStackSysComm[SYS_COMM_STACK_DEPTH];
StaticTask_t xTaskBufferSysComm;

/* msgQ start address defined in lds */
extern char __queue_o1[];
extern char __queue_i0[];
extern char __queue_i1[];
extern char __queue_o0[];

static MV_SM_MsgQ * msgq_output0 = NULL;
static MV_SM_MsgQ * msgq_output1 = NULL;
static MV_SM_MsgQ * msgq_input0 = NULL;
static MV_SM_MsgQ * msgq_input1 = NULL;

/******************************************************************************
*                             Function definitions
******************************************************************************/

/**
 * \brief   Gets the input message queue by index.
 *
 * \param   index The index of the input queue (0 or 1).
 * \return  Pointer to the input message queue.
 */
static MV_SM_MsgQ * get_msgq_input(int32_t index)
{
    if(index == 0)
        return msgq_input0;
    else
        return msgq_input1;
}

/**
 * \brief   Gets the output message queue by index.
 *
 * \param   index The index of the output queue (0 or 1).
 * \return  Pointer to the output message queue.
 */
static MV_SM_MsgQ * get_msgq_output(int32_t index)
{
    if(index == 0)
        return msgq_output0;
    else
        return msgq_output1;
}

/**
 * \brief   Dispatches a message to the appropriate module handler.
 *
 * \param   msg Pointer to the message to dispatch.
 */
static void try_to_dispatch_msg(MV_SM_Message * msg)
{
    hresult ret = S_OK;
    rt_module_desc_t * module = NULL;
    int32_t i = 0;

    for(i = 0; ;i++) {
        module = get_rt_module_desc(i);

        if(module == NULL)
            break;

        if(module->msg_handle != NULL) {
            if((msg->m_iModuleID == BROADCAST_MSG) ||
                (msg->m_iModuleID == module->module_id)) {
                /* rom_msg_trace(msg, (void *)msgproc->msg_func); */
                ret = module->msg_handle(msg->m_pucMsgBody, msg->m_iMsgLen);
                /* rom_msg_handler_leave(); */
                if(ret != S_OK) {
                    /*    msg->m_iModuleID, msgproc->moduleid); */
                }
                if (msg->m_iModuleID == module->module_id)
                    break;
            }
        }
    }
}

/**
 * \brief   Communication task that processes incoming messages.
 *
 * \param   para Unused parameter.
 */
static void comm_task(void * para)
{
    MV_SM_MsgQ * msgQ = NULL;
    MV_SM_Message * msg = NULL;
    int32_t i = 0;

    while(1) {
        /* fetch message from msgQ (external) */
        for(i = 0; i < SM_RECV_Q_CNT; i++) {
            msgQ = get_msgq_input(i);
            if(msgQ->m_iReadTotal < msgQ->m_iWriteTotal) {
                /* read the received message */
                msg = (MV_SM_Message*)(&(msgQ->m_Queue[msgQ->m_iRead]));
                /* dispatch the message */
                try_to_dispatch_msg(msg);

                msgQ->m_iRead += SM_MSG_SIZE;
                if(msgQ->m_iRead >= SM_MSGQ_SIZE ) {
                    msgQ->m_iRead -= SM_MSGQ_SIZE;
                }
                msgQ->m_iReadTotal += SM_MSG_SIZE;
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/**
 * \brief   Creates the communication task and initializes message queues.
 */
static void __attribute__((used)) create_comm_task(void)
{
    msgq_output0 = (MV_SM_MsgQ *)__queue_o0;
    msgq_output1 = (MV_SM_MsgQ *)__queue_o1;
    msgq_input0 = (MV_SM_MsgQ *)__queue_i0;
    msgq_input1 = (MV_SM_MsgQ *)__queue_i1;

    /* clear msgQ */
    memset((void *)msgq_output0, 0, SM_MSGQ_TOTAL_SIZE);
    memset((void *)msgq_output1, 0, SM_MSGQ_TOTAL_SIZE);
    memset((void *)msgq_input0, 0, SM_MSGQ_TOTAL_SIZE);
    memset((void *)msgq_input1, 0, SM_MSGQ_TOTAL_SIZE);

    TaskHandle_t handle;

    handle = xTaskCreateStatic(
                            comm_task,
                            "comm",
                            SYS_COMM_STACK_DEPTH,         /* Stack depth (in words) */
                            NULL,                               /* Task parameter */
                            SYS_COMM_TASK_PRIORITY,       /* Task priority */
                            xStackSysComm,                 /* Stack buffer */
                            &xTaskBufferSysComm            /* Task control block (TCB) */
                            );
}

/**
 * \brief   Sends an internal message to modules.
 *
 * \param   moduleID The module ID to send to.
 * \param   pMsgBody Pointer to the message body.
 * \param   len Length of the message.
 * \return  S_OK on success, S_FALSE on failure.
 */
int32_t sm_send_internal_msg(int32_t moduleID, uint8_t * pMsgBody, int32_t len)
{
    hresult ret = S_OK;
    MV_SM_Message msg;
    rt_module_desc_t * module = NULL;
    int32_t i = 0;

    if (len > SM_MSG_BODY_SIZE) {
        LOG_INFO(LOG_MOD_SYSTEM, "message length %d exceeds limit %d\n", len, SM_MSG_BODY_SIZE);
        return S_FALSE;
    }

    msg.m_iModuleID = (short)moduleID;
    msg.m_iMsgLen = (short)len;

    for (i = 0; i < len; i++) {
        msg.m_pucMsgBody[i] = ((char *)pMsgBody)[i];
    }

    for(i = 0; ; i++) {
        module = get_rt_module_desc(i);
        if (module == NULL)
            break;
        if (module->in_msg_handle != NULL) {
            if((msg.m_iModuleID == BROADCAST_MSG) ||
                (msg.m_iModuleID == module->module_id)) {
                ret = module->in_msg_handle(msg.m_pucMsgBody, msg.m_iMsgLen);
                if(ret != S_OK) {
                   LOG_DEBUG(LOG_MOD_SYSTEM, "Failed to handle msg module %d\n", module->module_id);
                }
                if (msg.m_iModuleID == module->module_id)
                    break;
            } else {
                LOG_DEBUG(LOG_MOD_SYSTEM, "Module 0x%X doesn't support internal msg\n", module->module_id);
            }
        }
    }

    return S_OK;
}

/**
 * \brief   Sends a message to the SM.
 *
 * \param   iModuleID The module ID.
 * \param   pMsgBody Pointer to the message body.
 * \param   iLen Length of the message.
 * \return  S_OK on success, -1 on failure.
 */
int32_t MV_SM_Send_Msg(int32_t iModuleID, uint8_t * pMsgBody, int32_t iLen )
{
    int32_t i;
    volatile MV_SM_MsgQ *MsgQ;
    volatile MV_SM_Message *Msg;

    if (iLen > 28)
        iLen = 28;

    MsgQ = get_msgq_input(0);

    /* message queue full, ignore the newest message */
    if (MsgQ->m_iRead == MsgQ->m_iWrite && MsgQ->m_iReadTotal != MsgQ->m_iWriteTotal) {
        LOG_INFO(LOG_MOD_SYSTEM, "-----------------> [BL] %s MsgQ Full!\n", __func__);
        return -1;
    }

    Msg = (MV_SM_Message*)(&(MsgQ->m_Queue[MsgQ->m_iWrite]));
    Msg->m_iModuleID = iModuleID;
    Msg->m_iMsgLen = iLen;

    for( i = 0 ; i < iLen ; i ++ )
    {
        (Msg->m_pucMsgBody[i]) = ((char*)pMsgBody)[i];
    }

    MsgQ->m_iWrite += SM_MSG_SIZE;
    if( MsgQ->m_iWrite >= SM_MSGQ_SIZE ) {
            MsgQ->m_iWrite -= SM_MSGQ_SIZE;
    }
    MsgQ->m_iWriteTotal += SM_MSG_SIZE;
    /* ensure data are written to SM DTCM before return */
    __DSB();

    return S_OK;
}

/**
 * \brief   Sends a message from SM to external.
 *
 * \param   moduleID The module ID.
 * \param   pMsgBody Pointer to the message body.
 * \param   len Length of the message.
 * \return  S_OK on success, S_FALSE on failure.
 */
int32_t sm_send_msg(int16_t moduleID, uint8_t * pMsgBody, int16_t len)
{
    MV_SM_MsgQ *msgQ = get_msgq_output(0);
    MV_SM_Message *msg = NULL;
    int32_t i = 0;

    if (len > SM_MSG_BODY_SIZE) {
        return S_FALSE;
    }

    msg = (MV_SM_Message*)(&(msgQ->m_Queue[msgQ->m_iWrite]));

    if((msgQ->m_iRead == msgQ->m_iWrite)
        && (msgQ->m_iReadTotal != msgQ->m_iWriteTotal))    {
        return S_FALSE;
    }

    msg->m_iModuleID = (short)moduleID;
    msg->m_iMsgLen = (short)len;
    for(i = 0;i < len;i++) {
        msg->m_pucMsgBody[i] = ((char *)pMsgBody)[i];
    }

    msgQ->m_iWrite += SM_MSG_SIZE;
    if(msgQ->m_iWrite >= SM_MSGQ_SIZE) {
        msgQ->m_iWrite -= SM_MSGQ_SIZE;
    }

    msgQ->m_iWriteTotal += SM_MSG_SIZE;
    LOG_DEBUG(LOG_MOD_SYSTEM, "rt: %d\n", msgQ->m_iReadTotal);
    LOG_DEBUG(LOG_MOD_SYSTEM, "wt: %d\n", msgQ->m_iWriteTotal);

    /*
     * TBD
     * When sending message to CPU0, the SM to SoC interrupt is raised together.
     * reg.u32 = MV_SM_READ_REG32(SM_MEMMAP_SYS_CTRL_BASE + RA_smSysCtl_SM_CTRL);
     * reg.uSM_CTRL_SM2SOC_SW_INTR = 1; //enable interrupt
     * MV_SM_WRITE_REG32(SM_MEMMAP_SYS_CTRL_BASE + RA_smSysCtl_SM_CTRL, reg.u32);
     */

    return S_OK;
}

DECLARE_RT_MODULE(
    comm,
    MV_SM_ID_COMM,
    NULL,
    create_comm_task,
    NULL,
    NULL
);
