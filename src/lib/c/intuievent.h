/*
** Header file for Intuition-based ACE event trapping.
** Copyright (C) 1998 David Benn
** 
** Licensed under the Apache License, Version 2.0 (the "License");
** you may not use this file except in compliance with the License.
** You may obtain a copy of the License at
**
**     http://www.apache.org/licenses/LICENSE-2.0
**
** Unless required by applicable law or agreed to in writing, software
** distributed under the License is distributed on an "AS IS" BASIS,
** WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
** See the License for the specific language governing permissions and
** limitations under the License.
**
** Originally released by David Benn under the GNU General Public License
** (version 2 or later). Relicensed under the Apache License 2.0 with the
** permission of David Benn. See the NOTICE file.
**
** Author: David J Benn
**   Date: 24th July 1994
*/

#include <exec/types.h>

/* types */
typedef	struct IntuiInfoStruct {
	ULONG 	Class;
	USHORT 	Code;
	USHORT	GadgetID;
} IntuiInfo;
 
/* functions */
extern	IntuiInfo *GetIntuiEvent();
extern	void ClearIntuiEvent();
