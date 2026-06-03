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

#ifndef __SM_IO_H
#define __SM_IO_H


/************************************************************
    register access
************************************************************/

#define MV_SM_READ_REG32( reg )		( *( (volatile unsigned int *)( reg ) ) )
#define MV_SM_READ_REG8( reg )		( *( (volatile unsigned char *)( reg ) ) )
#define MV_SM_WRITE_REG32( reg, value )	( *( (volatile unsigned int *)( reg ) ) = (unsigned int)( value ) )
#define MV_SM_WRITE_REG8( reg, value )	( *( (volatile unsigned char *)( reg ) ) = (unsigned char)( value ) )

#define BFM_HOST_Bus_Write32(offset, val)       ((*(volatile unsigned int*)(offset))=val)
#define BFM_HOST_Bus_Read32(offset, holder)     ((*(volatile unsigned int*)(holder))=(*(volatile unsigned int*)(offset)))
#define BFM_HOST_Bus_Write16(offset, val)       ((*(volatile unsigned short*)(offset))=val)
#define BFM_HOST_Bus_Read16(offset, holder)     ((*(volatile unsigned short*)(holder))=(*(volatile unsigned short*)(offset)))
#define BFM_HOST_Bus_Write8(offset, val)        ((*(volatile unsigned char*)(offset))=val)
#define BFM_HOST_Bus_Read8(offset, holder)      ((*(volatile unsigned char*)(holder))=(*(volatile unsigned char*)(offset)))

#endif