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
 * \file    sm_power_flow.c
 *
 * \brief   This file contains API and local functions for managing power flow states in the system manager.
 *
 */
/*******************************************************************************
*                              Include files
*******************************************************************************/
#include "FreeRTOS.h"
#include "task.h"
#include "sm_type.h"
#include "sm_io.h"
#include "global.h"
#include "sm_common.h"
#include "sm_rt_module.h"
#include "sm_comm.h"
#include "sm_state.h"
#include "logger.h"
#include "sm_power.h"
#if (defined(SM_RAM_TS_ENABLE) || defined(SM_RAM_PARAM_ENABLE))
#include "sm_mem_map_itcm.h"
#include "ram_ts.h"
#endif


/* Used to define all tasks stack depth */
#define DEFAULT_TASK_STACK_DEPTH           1024
#define SYS_POWER_FLOW_STACK_DEPTH         (DEFAULT_TASK_STACK_DEPTH * 4)

#define IDLE_TASK_PRIORITY                 (tskIDLE_PRIORITY)
#define SYS_POWER_FLOW_TASK_PRIORITY       (tskIDLE_PRIORITY + 1)

#define POWEROFF2POWERON 1
#define POWERON2OKTIME 1
#define ASSERT2DEASSERTTIME 1 //this time should be longer

#define REBOOTFLAG_MAGIC        (0xF5F5F5F5)
#define RTS_KEY_BOOTREASON        "boot_reason"

/*************************************/
/* default standby type */
/*************************************/
#define DEFAULT_STANDBY_REQUEST_TYPE    MV_SM_POWER_LOWPOWERSTANDBY_REQUEST

typedef struct {
        uint32_t magic;
        uint32_t flag;
} rebootflag_t;


/*******************************************************************************
*                             Static Constants
*******************************************************************************/
const static char* flow_name[] = {
    "---Active to Lowpower Standby---",
    "---Active to Normal Standby---",
    "---Active to Suspend---",

    "---Lowpower Standby to Active---",
    "---Normal Standby to Active---",
    "---Suspend to Active---",

    "---Sysreset to Lowpower Standby---",
    "---Sysreset to Normal Standby---",
    "---Sysreset to Active---",

    "---Cold to Lowpower Standby---",

    "---Idle---",
};

/*****************************************************************************
*                             Variable definitions
******************************************************************************/
StackType_t  xStackSysPowerFlow[SYS_POWER_FLOW_STACK_DEPTH];
StaticTask_t xTaskBufferSysPowerFlow;

bool bFastboot = false;
bool bFastboot_Standby = false;
bool bRequest_Poweron = false;
static bool is_get_rsp = false;
static bool is_linux_ready = false;
static mv_sm_standby_type standby_type = DEFAULT_STANDBY_REQUEST_TYPE;
static int32_t suspend_type = MV_SM_POWER_SUSPEND_TYPE_PWROFF;
static uint32_t power_mystatus = STA_INVALID;
static uint32_t power_myflow = FLOW_IDLE;
static uint32_t power_lasttime = 0;
volatile uint32_t    linux_resume_addr = 0xFFFFFFFF;
volatile struct wakeup_info wi = {MV_SM_WAKEUP_SOURCE_INVALID, {0, 0}};

/******************************************************************************
*                             Function definitions
******************************************************************************/

/**
 * \brief   Waits for a specified interval.
 *
 * \param   interval The interval to wait in milliseconds.
 * \return  Always returns true.
 */
static inline bool waittime(int32_t interval)
{
    uint32_t curr = xTaskGetTickCount();
    if ((curr - power_lasttime) >= (uint32_t)interval) {
        power_lasttime = curr;
        return true;
    }
    return false;
}

/**
 * \brief   Retrieves the current state of Linux readiness.
 *
 * \return  True if Linux is ready, false otherwise.
 */
bool mv_sm_get_linux_state(void)
{
    return is_linux_ready;
}

/**
 * \brief   Broadcasts the current power flow type and status to other modules.
 */
static void mv_sm_power_broadcast_power_state()
{
    uint32_t msg[3];

    msg[0] = MV_SM_ID_POWER;
    msg[1] = power_myflow;
    msg[2] = power_mystatus;

    sm_send_internal_msg(BROADCAST_MSG, (uint8_t *)msg, sizeof(msg));
}

/**
 * \brief   Enters a specified power flow state.
 *
 * \param   flow The power flow to enter.
 * \return  S_OK on success, S_FALSE if another flow is already active.
 */
hresult mv_sm_power_enterflow(sm_power_flow flow)
{
    if((power_myflow != FLOW_IDLE) || (power_mystatus != STA_INVALID)) {
        LOG_ERROR(LOG_MOD_SYSTEM, "Last flow didn't finish. flow = %d, status = %d\n",
            power_myflow, power_mystatus);
        return S_FALSE;
    }

    is_linux_ready = false;
    power_mystatus = STA_ENTERFLOW;
    power_myflow = flow;
    power_lasttime = xTaskGetTickCount();
    return S_OK;
}

/**
 * \brief   Enters a power flow based on the current system state.
 *
 * \return  The result of entering the flow.
 */
hresult mv_sm_power_enterflow_bysmstate(const char* func)
{
    LOG_DEBUG(LOG_MOD_SYSTEM, "Enter flow by sm state in func %s\n", func);
    int32_t state = mv_sm_get_state();
    sm_power_flow flow = FLOW_IDLE;
    switch(state) {
    case MV_SM_STATE_LOWPOWERSTANDBY:
        flow = FLOW_LOWPOWERSTANDBY_2_ACTIVE;
        break;
    case MV_SM_STATE_NORMALSTANDBY:
        flow = FLOW_NORMALSTANDBY_2_ACTIVE;
        break;
    case MV_SM_STATE_SUSPEND:
        flow = FLOW_SUSPEND_2_ACTIVE;
        break;
    default:
        LOG_INFO(LOG_MOD_SYSTEM, "don't support 0x%x\n", state);
        break;
    }
    return mv_sm_power_enterflow(flow);
}

/**
 * \brief   Leaves the current power flow and resets to idle state.
 */
void mv_sm_power_leaveflow(void)
{
    mv_sm_power_broadcast_power_state();
    power_mystatus = STA_INVALID;
    power_myflow = FLOW_IDLE;
}

/**
 * \brief   Handles the power-on sequence from power-on to power-ok status.
 *
 * \return  S_OK on success, S_FALSE on error.
 */
static hresult mv_sm_power_soc_poweron_2_powerok()
{
    switch(power_mystatus) {
    case STA_POWERON:
        if(waittime(POWEROFF2POWERON)) {
            mv_sm_power_broadcast_power_state();
            mv_sm_power_socpoweron();
            power_mystatus = STA_POWEROK;
        }
        break;
    case STA_POWEROK:
        if(waittime(POWERON2OKTIME)) {
            if(mv_sm_power_soc_power_status() != S_OK) {
                /* reset time and wait again. */
                /* power_lasttime = mv_sm_timer_gettimems(); */
            } else {
                mv_sm_power_broadcast_power_state();
                soc_deassert();
                power_mystatus = STA_WAITRSP;
            }
        }
        break;
    default:
        LOG_ERROR(LOG_MOD_SYSTEM, "should not come here. flow = %d, status = %d\n",
            power_myflow, power_mystatus);
        return S_FALSE;
    }
    return S_OK;
}

/**
 * \brief   Handles the assert to deassert sequence for SoC.
 *
 * \return  S_OK if response received, S_FALSE otherwise.
 */
static hresult mv_sm_power_soc_assert_2_deassert()
{
    hresult ret = S_FALSE;
    switch(power_mystatus) {
    case STA_ASSERT:
        mv_sm_power_broadcast_power_state();
        /* peripheral_assert(); */
        /* soc_assert(); */
        power_mystatus = STA_DEASSERT;
        break;
    case STA_DEASSERT:
        /* hold assert 100ms */
        if(waittime(ASSERT2DEASSERTTIME)) {
            // peripheral_deassert();
            mv_sm_power_broadcast_power_state();
            power_mystatus = STA_POWERON;
        }
        break;
    case STA_WAITRSP:
        /* just loop here to wait rsp msg. do nothing */
        if(is_get_rsp) {
            is_get_rsp = false;
            ret = S_OK;
        }
        ret = S_OK;
        break;
    default:
        LOG_ERROR(LOG_MOD_SYSTEM, "should not come here. flow = %d, status = %d\n",
            power_myflow, power_mystatus);
        break;
    }
    return ret;
}

/**
 * \brief   Handles the warmdown power flow (active to standby/suspend).
 *
 * \param   flow The specific warmdown flow.
 * \return  S_OK on success, S_FALSE on error.
 */
static hresult mv_sm_power_flow_warmdown(sm_power_flow flow)
{
    if(flow != power_myflow) {
        LOG_ERROR(LOG_MOD_SYSTEM, "flow doens't match. %d != %d\n", flow, power_myflow);
        power_myflow = FLOW_IDLE;
        return S_FALSE;
    }

    switch(power_mystatus) {
    case STA_ENTERFLOW:
        mv_sm_power_broadcast_power_state();
        switch(flow) {
        case FLOW_ACTIVE_2_LOWPOWERSTANDBY:
            mv_sm_set_state(MV_SM_STATE_ACTIVE_2_LOWPOWERSTANDBY);
            /* FIXME */
            mv_sm_set_boot_flag(MV_SOC_STATE_ACTIVE_2_NORMALSTANDBY);
            power_mystatus = STA_POWEROFF;
            break;
        case FLOW_ACTIVE_2_NORMALSTANDBY:
            mv_sm_set_state(MV_SM_STATE_ACTIVE_2_NORMALSTANDBY);
            mv_sm_set_boot_flag(MV_SOC_STATE_ACTIVE_2_NORMALSTANDBY);
            power_mystatus = STA_POWEROFF;
            break;
        case FLOW_ACTIVE_2_SUSPEND:
            mv_sm_set_state(MV_SM_STATE_ACTIVE_2_SUSPEND);
            mv_sm_set_boot_flag(MV_SOC_STATE_SUSPEND_REQUEST);

            if (suspend_type == MV_SM_POWER_SUSPEND_TYPE_WFI) {
                /* no power operations in WFI enabled case */
                power_mystatus = STA_LEAVEFLOW;
            } else {
                /*
                 * Assert & Deassert are skipped in suspend flow,
                 * since they would make SoC to do some re-init, such
                 * as memory controller, it could result in data loss.
                 */
                power_mystatus = STA_WAITRSP;
            }
            break;
        default:
            break;
        }
        break;
    case STA_ASSERT:
    case STA_DEASSERT:
    case STA_WAITRSP:
        if(S_OK == mv_sm_power_soc_assert_2_deassert()) {
            power_mystatus = STA_POWEROFF;
        }
        break;
    case STA_POWEROFF:
        mv_sm_power_socpoweroff();
        power_mystatus = STA_LEAVEFLOW;
        break;
    case STA_LEAVEFLOW:
        switch(power_myflow) {
        case FLOW_ACTIVE_2_LOWPOWERSTANDBY:
            mv_sm_set_state(MV_SM_STATE_LOWPOWERSTANDBY);
            break;
        case FLOW_ACTIVE_2_NORMALSTANDBY:
            mv_sm_set_state(MV_SM_STATE_NORMALSTANDBY);
            break;
        case FLOW_ACTIVE_2_SUSPEND:
            mv_sm_set_state(MV_SM_STATE_SUSPEND);
            break;
        default:
            LOG_ERROR(LOG_MOD_SYSTEM, "should not come here. flow = %d\n",
                power_myflow);
            break;
        }
        mv_sm_power_leaveflow();
        break;
    default:
        LOG_ERROR(LOG_MOD_SYSTEM, "should not come here. flow = %d, status = %d\n",
            power_myflow, power_mystatus);
        break;
    }

    return S_OK;
}

/**
 * \brief   Handles the colddown power flow (cold to lowpower standby).
 *
 * \param   flow The specific colddown flow.
 * \return  S_OK on success, S_FALSE on error.
 */
static hresult mv_sm_power_flow_colddown(sm_power_flow flow)
{
    if (flow != power_myflow) {
        LOG_ERROR(LOG_MOD_SYSTEM, "flow doens't match. %d != %d\n", flow, power_myflow);
        power_myflow = FLOW_IDLE;
        return S_FALSE;
    }

    switch (power_mystatus) {
    case STA_ENTERFLOW:
        mv_sm_power_broadcast_power_state();
        power_mystatus = STA_POWEROFF;
        break;
    case STA_POWEROFF:
        mv_sm_power_socpoweroff();
        power_mystatus = STA_LEAVEFLOW;
        break;
    case STA_LEAVEFLOW:
        mv_sm_set_state(MV_SM_STATE_LOWPOWERSTANDBY);
        mv_sm_power_leaveflow();
        if (bRequest_Poweron) {
            LOG_INFO(LOG_MOD_SYSTEM, "Enter active soon\n");
            mv_sm_power_setwakeupsource(MV_SM_WAKEUP_SOURCE_INVALID);
            mv_sm_power_enterflow_bysmstate(__func__);
            bRequest_Poweron = false;
        }
        break;
    default:
        LOG_ERROR(LOG_MOD_SYSTEM, "should not come here. flow = %d, status = %d\n",
            power_myflow, power_mystatus);
        break;
    }

    return S_OK;
}

/**
 * \brief   Triggers an interrupt from SM to SoC.
 */
static void mv_sm_trigger_irq_2_soc(void)
{
    /* TODO */
}

/**
 * \brief   Handles the warmup power flow (standby/suspend to active).
 *
 * \param   flow The specific warmup flow.
 * \return  S_OK on success, S_FALSE on error.
 */
static hresult mv_sm_power_flow_warmup(sm_power_flow flow)
{
    if (flow != power_myflow) {
        LOG_ERROR(LOG_MOD_SYSTEM, "flow doens't match. %d != %d\n", flow, power_myflow);
        power_myflow = FLOW_IDLE;
        return S_FALSE;
    }

    switch (power_mystatus) {
    case STA_ENTERFLOW:
        mv_sm_power_broadcast_power_state();
        mv_sm_set_state(MV_SM_STATE_STANDBY_2_ACTIVE);
        power_mystatus = STA_ASSERT;
        switch(flow) {
        case FLOW_LOWPOWERSTANDBY_2_ACTIVE:
            mv_sm_set_boot_flag(MV_SOC_STATE_LOWPOWERSTANDBY_2_ACTIVE);
            break;
        case FLOW_NORMALSTANDBY_2_ACTIVE:
            /*
             * FIXME: After bootloader side for Normal Standby
             *        feature completed, we should update this line
             */
            mv_sm_set_boot_flag(MV_SOC_STATE_LOWPOWERSTANDBY_2_ACTIVE);
            break;
        case FLOW_SUSPEND_2_ACTIVE:
            mv_sm_set_boot_flag(MV_SOC_STATE_SUSPEND_2_ACTIVE);
            break;
        default:
            break;
        }
        break;
    case STA_POWERON:
        if (mv_sm_get_boot_flag() == MV_SOC_STATE_SUSPEND_2_ACTIVE) {
            if (suspend_type == MV_SM_POWER_SUSPEND_TYPE_WFI) {
                is_get_rsp = false;
                /* just trigger a irq to soc, otherwise, there will be a redundant msg */
                mv_sm_trigger_irq_2_soc();
                power_mystatus = STA_LEAVEFLOW;
                break;
            }
            /*
             * else regard suspend_type as PWROFF
             * do nothing and let it fall through to power cycle
             */
        }
    case STA_POWEROK:
        mv_sm_power_soc_poweron_2_powerok();
        break;
    case STA_ASSERT:
        /* assert is not needed while warm up */
        power_mystatus = STA_DEASSERT;
        break;
    case STA_DEASSERT:
    case STA_WAITRSP:
        if(S_OK == mv_sm_power_soc_assert_2_deassert()) {
            power_mystatus = STA_LEAVEFLOW;
        }
        break;
    case STA_LEAVEFLOW:
        mv_sm_set_state(MV_SM_STATE_ACTIVE);
        mv_sm_set_boot_flag(MV_SOC_STATE_POWERON);
        mv_sm_power_leaveflow();
        break;
    default:
        LOG_ERROR(LOG_MOD_SYSTEM, "should not come here. flow = %d, status = %d\n",
            power_myflow, power_mystatus);
        break;
    }

    return S_OK;
}

/**
 * \brief   Handles the system reset power flow.
 *
 * \param   flow The specific reset flow.
 * \return  S_OK on success, S_FALSE on error.
 */
static hresult mv_sm_power_flow_sysreset(sm_power_flow flow)
{
    if (flow != power_myflow) {
        LOG_ERROR(LOG_MOD_SYSTEM, "flow doens't match. %d != %d\n", flow, power_myflow);
        power_myflow = FLOW_IDLE;
        return S_FALSE;
    }

    mv_sm_power_broadcast_power_state();

    switch (power_mystatus) {
    case STA_ENTERFLOW:
        power_mystatus = STA_ASSERT;
        switch(flow) {
        case FLOW_SYSRESET_2_ACTIVE:
            mv_sm_set_boot_flag(MV_SOC_STATE_SYSRESET_2_ACTIVE);
            break;
        case FLOW_SYSRESET_2_LOWPOWERSTANDBY:
            mv_sm_set_boot_flag(MV_SOC_STATE_SYSRESET_2_LOWPOWERSTANDBY);
            break;
        case FLOW_SYSRESET_2_NORMALSTANDBY:
            mv_sm_set_boot_flag(MV_SOC_STATE_SYSRESET_2_NORMALSTANDBY);
            break;
        default:
            break;
        }
        break;
    case STA_POWEROFF:
        mv_sm_power_broadcast_power_state();
        mv_sm_power_socpoweroff();
        power_mystatus = STA_DEASSERT;
        break;
    case STA_POWERON:
    case STA_POWEROK:
        mv_sm_power_soc_poweron_2_powerok();
        break;
    case STA_ASSERT:
        soc_assert();
        power_mystatus = STA_DEASSERT;
        break;
    case STA_WAITRSP:
        if(S_OK == mv_sm_power_soc_assert_2_deassert()) {
            power_mystatus = STA_LEAVEFLOW;
        }
        break;
    case STA_DEASSERT:
        mv_sm_power_soc_assert_2_deassert();
        break;
    case STA_LEAVEFLOW:
        mv_sm_power_leaveflow();
        break;
    default:
        LOG_ERROR(LOG_MOD_SYSTEM, "should not come here. flow = %d, status = %d\n",
            power_myflow, power_mystatus);
        break;
    }

    return S_OK;
}

/**
 * \brief   Handles the idle power flow state.
 *
 * \return  S_OK.
 */
static hresult mv_sm_power_flow_idle()
{
    return S_OK;
}

/**
 * \brief   Main power task function that runs the power flow state machine.
 *
 * \param   data Unused parameter.
 * \return  S_OK.
 */
static int32_t mv_sm_power_task(void * data)
{
    switch (power_myflow) {
    case FLOW_COLD_2_LOWPOWERSTANDBY:
        mv_sm_power_flow_colddown(power_myflow);
        break;
    case FLOW_ACTIVE_2_LOWPOWERSTANDBY:
    case FLOW_ACTIVE_2_NORMALSTANDBY:
    case FLOW_ACTIVE_2_SUSPEND:
        mv_sm_power_flow_warmdown(power_myflow);
        break;
    case FLOW_LOWPOWERSTANDBY_2_ACTIVE:
    case FLOW_NORMALSTANDBY_2_ACTIVE:
    case FLOW_SUSPEND_2_ACTIVE:
        mv_sm_power_flow_warmup(power_myflow);
        break;
    case FLOW_SYSRESET_2_ACTIVE:
        mv_sm_power_flow_sysreset(power_myflow);
        break;
    case FLOW_IDLE:
        mv_sm_power_flow_idle();
        break;
    default:
        LOG_ERROR(LOG_MOD_SYSTEM, "Unknow power flow: flow = %d, status = %d\n", power_myflow, power_mystatus);
        break;
    }
    vTaskDelay(pdMS_TO_TICKS(1));
    return S_OK;
}

/**
 * \brief   Sets the wakeup source for the system.
 *
 * \param   ws The wakeup source type.
 * \return  S_OK.
 */
hresult mv_sm_power_setwakeupsource(int32_t ws)
{
    wi.wakeup_source = (mv_sm_wakeup_source_t)ws;

    switch (wi.wakeup_source)
    {
    case MV_SM_WAKEUP_SOURCE_IR:
        break;
    case MV_SM_WAKEUP_SOURCE_WIFI:
        break;
    case MV_SM_WAKEUP_SOURCE_BT:
        break;
    case MV_SM_WAKEUP_SOURCE_WOL:
        break;
    case MV_SM_WAKEUP_SOURCE_VGA:
        break;
    case MV_SM_WAKEUP_SOURCE_CEC:
        break;
    case MV_SM_WAKEUP_SOURCE_TIMER:
        break;
    case MV_SM_WAKEUP_SOURCE_BUTTON:
        break;
    case MV_SM_WAKEUP_SOURCE_INVALID:
    default:
        LOG_INFO(LOG_MOD_SYSTEM, "Unknow wake up source (%d)!\n", wi.wakeup_source);
        break;
    }

    return S_OK;
}

/**
 * \brief   Sets the payload for the wakeup source.
 *
 * \param   value The payload value.
 */
void mv_sm_power_setwakeuppayload(uint32_t value)
{
    wi.payload[0] = value;
}

/**
 * \brief   Sets the reboot reason.
 *
 * \param   reboot_reason The reason for reboot.
 */
void sm_set_reboot_reason(uint32_t reboot_reason)
{
#if defined(SM_RAM_TS_ENABLE)
    char rebootflag[8];

    sprintf(rebootflag,"%d", reboot_reason);
    if (ram_ts_set(RTS_KEY_BOOTREASON, rebootflag))
        LOG_ERROR(LOG_MOD_SYSTEM, "RTS set boot reason fail!!!\n");
#elif defined(SM_RAM_PARAM_ENABLE)
    rebootflag_t * g_rebootflag = (rebootflag_t *)(uintptr_t)(SM_REBOOTREASON_ADDR);

    g_rebootflag->magic = REBOOTFLAG_MAGIC;
    g_rebootflag->flag = reboot_reason;
#endif
    return;
}

/**
 * \brief   Processes power-related messages.
 *
 * \param   data The message data.
 * \param   len The length of the data.
 * \return  S_OK.
 */
static int32_t __attribute__((used)) mv_sm_process_power_msg(void * data, int32_t len)
{
    int32_t isysstate, iMsgType, iMsgContent;
    uint32_t msg_send[2];

    isysstate = mv_sm_get_state();
    iMsgType = *(int32_t*)data;
    iMsgContent=*(((int32_t *)data) + 1);

    switch (isysstate)
    {
    case MV_SM_STATE_COLD:
        if (iMsgType == MV_SoC_STATE_COLDBOOT)
            mv_sm_power_enterflow(FLOW_COLD_2_LOWPOWERSTANDBY);
        else if (iMsgType == MV_SoC_STATE_SYSPOWERON)
            bRequest_Poweron = true;
        break;
    case MV_SM_STATE_ACTIVE:
        /* Only process warm down request */
        switch(iMsgType)
        {
        case MV_SM_IR_Linuxready:
            {
                is_linux_ready = true;
                if(wi.wakeup_source == MV_SM_WAKEUP_SOURCE_TIMER) {
                    sm_send_msg(MV_SM_ID_POWER , (uint8_t *)(&wi), sizeof(struct wakeup_info));
                }
                break;
            }
        case MV_SM_POWER_LOWPOWERSTANDBY_REQUEST:
            {
                standby_type = MV_SM_POWER_LOWPOWERSTANDBY_REQUEST;
                break;
            }
        case MV_SM_POWER_NORMALSTANDBY_REQUEST:
            {
                standby_type = MV_SM_POWER_NORMALSTANDBY_REQUEST;
                break;
            }
        case MV_SM_POWER_STANDBY_REQUEST:
            {
                if(standby_type == MV_SM_POWER_LOWPOWERSTANDBY_REQUEST)
                    mv_sm_power_enterflow(FLOW_ACTIVE_2_LOWPOWERSTANDBY);
                else
                    mv_sm_power_enterflow(FLOW_ACTIVE_2_NORMALSTANDBY);
                break;
            }
        case MV_SM_POWER_SUSPEND_REQUEST:
            {
                linux_resume_addr = iMsgContent ;
                mv_sm_power_enterflow(FLOW_ACTIVE_2_SUSPEND);
                break;
            }
        case MV_SM_POWER_WAKEUP_SOURCE_REQUEST:
            {
                sm_send_msg(MV_SM_ID_POWER , (uint8_t *)(&wi), sizeof(struct wakeup_info));
                if(iMsgContent)  // clear the payload of wakeup source
                    mv_sm_power_setwakeuppayload(0);
                break;
            }
        case MV_SM_POWER_BOOTUP_FLAG_REQUEST:
            {
                uint32_t power_bootup_flag = mv_sm_get_boot_flag();
                sm_send_msg(MV_SM_ID_POWER , (uint8_t *)(&power_bootup_flag), sizeof(power_bootup_flag));
                break;
            }
        case MV_SM_POWER_CURR_TIME_REQUEST:
            {
                /* TODO */
                break;
            }
        case MV_SM_POWER_WARMDOWN_TIME:
            {
                sm_setup_power_down_timer(iMsgContent);
                break;
            }
        case MV_SM_POWER_WARMUP_TIME_REQUEST:
            {
                int32_t remain_time = 0;
                sm_send_msg(MV_SM_ID_POWER, (uint8_t*)(&remain_time), sizeof(remain_time));
                break;
            }
        case MV_SM_POWER_WARMUP_TIME:
            {
                sm_setup_power_up_timer(iMsgContent, false);
                break;
            }
        case MV_SM_POWER_SYS_RESET:
            {
                sm_set_reboot_reason(REBOOT);
                mv_sm_power_enterflow(FLOW_SYSRESET_2_ACTIVE);
                break;
            }
        case MV_SM_POWER_FASTBOOT_ENABLE:
            {
                bFastboot = true;
                break;
            }
        case MV_SM_POWER_FASTBOOT_DISABLE:
            {
                bFastboot = false;
                break;
            }
        case MV_SM_GET_SUSPEND_RESUME_TIME:
            {
                sm_send_msg(MV_SM_ID_POWER, (uint8_t *)msg_send, sizeof(msg_send)) ;
                break;
            }
        default:
            break;
        }
        break;
    case MV_SM_STATE_ACTIVE_2_LOWPOWERSTANDBY:
    case MV_SM_STATE_ACTIVE_2_NORMALSTANDBY:
        if((iMsgType == MV_SM_ACTIVE_2_LOWPOWERSTANDBY_RESP)
            || (iMsgType == MV_SM_ACTIVE_2_NORMALSTANDBY_RESP)) {
            /* set_linux_startaddr(0xFFFFFFFF); */
        }
        break;
    case MV_SM_STATE_ACTIVE_2_SUSPEND:
        if(iMsgType == MV_SM_ACTIVE_2_SUSPEND_RESP) {
            /* set_linux_startaddr(linux_resume_addr); */
            is_get_rsp = true;
            mv_sm_set_boot_flag(MV_SOC_STATE_ACTIVE_2_SUSPEND);
        }
        break;
    case MV_SM_STATE_STANDBY_2_ACTIVE:  // we only need to know SOC has warmed up
        {
            if((iMsgType == MV_SM_LOWPOWERSTANDBY_2_ACTIVE_RESP)
                || (iMsgType == MV_SM_NORMALSTANDBY_2_ACTIVE_RESP)
                || (iMsgType == MV_SM_SUSPEND_2_ACTIVE_RESP)
                || (iMsgType == MV_SM_COLD_2_ACTIVE_RESP)) {
                is_get_rsp = true;
            }
        }
        break;
    case MV_SM_STATE_SUSPEND:
        if(iMsgType == MV_SM_IR_Linuxready) {
            mv_sm_power_setwakeupsource(MV_SM_WAKEUP_SOURCE_INVALID);
            mv_sm_power_enterflow_bysmstate(__func__);
        }
        break;
    default:
        break;
    }

    return S_OK;
}

/**
 * \brief   The power task loop.
 *
 * \param   para Unused parameter.
 */
static void power_task(void * para)
{
    for ( ;; ) {
        mv_sm_power_task(para);
    }
}

/**
 * \brief   Creates the power task.
 */
static void __attribute__((used)) create_power_task(void)
{
    TaskHandle_t handle;

    handle = xTaskCreateStatic(
                            power_task,
                            "power",
                            SYS_POWER_FLOW_STACK_DEPTH,         /* Stack depth (in words) */
                            NULL,                               /* Task parameter */
                            SYS_POWER_FLOW_TASK_PRIORITY,       /* Task priority */
                            xStackSysPowerFlow,                 /* Stack buffer */
                            &xTaskBufferSysPowerFlow            /* Task control block (TCB) */
                            );
}

 DECLARE_RT_MODULE(
     power,
     MV_SM_ID_POWER,
     NULL,
     create_power_task,
     mv_sm_process_power_msg,
     NULL
);
