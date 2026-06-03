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

#ifndef __SM_COMM_H
#define __SM_COMM_H

/*******************************************************************************
*                               Macro definitions
*******************************************************************************/
#define MSGQ_0 (0)
#define MSGQ_1 (1)

/*******************************************************************************
* Function Name: sm_send_msg
****************************************************************************//**
*
* Sends a message from SM to external.
*
* \param moduleID
* The module ID to send to.
*
* \param pMsgBody
* Pointer to the message body.
*
* \param len
* Length of the message.
*
* \return
* 0 on success, negative error code on failure.
*
*******************************************************************************/
int32_t sm_send_msg(int32_t moduleID, uint8_t * pMsgBody, int32_t len);

/*******************************************************************************
* Function Name: sm_send_internal_msg
****************************************************************************//**
*
* Sends an internal message within SM modules.
*
* \param moduleID
* The module ID to send to.
*
* \param pMsgBody
* Pointer to the message body.
*
* \param len
* Length of the message.
*
* \return
* 0 on success, negative error code on failure.
*
*******************************************************************************/
int32_t sm_send_internal_msg(int32_t moduleID, uint8_t * pMsgBody, int32_t len);

/**
 * \brief   Sends a message to the SM.
 *
 * \param   iModuleID The module ID.
 * \param   pMsgBody Pointer to the message body.
 * \param   iLen Length of the message.
 * \return  S_OK on success, -1 on failure.
 */
int32_t MV_SM_Send_Msg(int32_t iModuleID, uint8_t * pMsgBody, int32_t iLen );

#endif
