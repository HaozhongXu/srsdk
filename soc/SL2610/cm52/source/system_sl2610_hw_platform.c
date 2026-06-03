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

#include "syna_device.h"
#include "clk.h"
#if CONFIG_SECLIB_ENABLED
#include "secure_definition.h"
#endif /* CONFIG_SECLIB_ENABLED */
/*----------------------------------------------------------------------------
  Define clocks
 *----------------------------------------------------------------------------*/
#define  XTAL									(25000000UL)
#define  SYSTEM_CLOCK							(200*1000*1000) /* 200MHz */
#define  PERIPHERAL_CLOCK						(100000000UL)

/*----------------------------------------------------------------------------
  Externals
 *----------------------------------------------------------------------------*/
#if defined (__VTOR_PRESENT) && (__VTOR_PRESENT == 1U)
    extern uint32_t __VECTOR_TABLE;
#endif

/*----------------------------------------------------------------------------
  System Core Clock Variable
 *----------------------------------------------------------------------------*/
uint32_t SystemCoreClock = SYSTEM_CLOCK;
uint32_t SystemTickClock = XTAL;
uint32_t PeripheralClock = PERIPHERAL_CLOCK;

/*----------------------------------------------------------------------------
  System Core Clock update function
 *----------------------------------------------------------------------------*/
void SystemCoreClockUpdate (void)
{
    uint32_t system_core_clk;

    clk_get_rate(SOC_BASE_CLK, &system_core_clk);
    SystemCoreClock = system_core_clk;
    /* PeripheralClock = PERIPHERAL_CLOCK */	/* TODO: update according to clock tree if used */
}

void enable_fpu()
{
    /* Enable CP10 and CP11 */
    SCB->CPACR |= ((3U << 20U) | /* CP10 Full Access */
                   (3U << 22U) );/* CP11 Full Access */

    /* Enable Non-secure to acess CP11 and CP10 no matter FPU is used or not in non-secure code. */
    SCB->NSACR |= ((1U << 11U) | /* CP10 Full Access */
                   (1U << 10U) );/* CP11 Full Access */

    /* ASPEN = 1 ==> Hardware should automatically preserve floating point
        * context on exception entry and restore on exception return.
        * LSPEN = 1 ==> Enable lazy context save of FP state. */
    FPU->FPCCR |= FPU_FPCCR_ASPEN_Msk | FPU_FPCCR_LSPEN_Msk;

    __DSB();
    __ISB();
}

/*----------------------------------------------------------------------------
  System initialization function
 *----------------------------------------------------------------------------*/
void SystemInit (void)
{
#if defined (__VTOR_PRESENT) && (__VTOR_PRESENT == 1U)
    SCB->VTOR = (uint32_t)(&__VECTOR_TABLE);
#endif
    enable_fpu();

    /* Enable Loop and branch info cache */
    SCB->CCR |= SCB_CCR_LOB_Msk;

    /* Enable Branch Prediction */
    SCB->CCR |= SCB_CCR_BP_Msk;
    __DSB();
    __ISB();
#if CONFIG_SECLIB_ENABLED
    sau_init();
#endif

    /* Reset systick pending to 0 via bit 25 */
    SCB->ICSR |= SCB_ICSR_PENDSTCLR_Msk;
}
