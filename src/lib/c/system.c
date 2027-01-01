/*
** db.lib module: void 	SYSTEM command-string
**		  short	SYSTEM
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
**   Date: 27th December 1993,
**	   5th January 1994
*/

#include <exec/types.h>
#include <exec/execbase.h>
#include <dos/dosextens.h>
#include "lib_protos.h"

/* externals */
extern	BPTR 	stdout;
extern	struct 	ExecBase *AbsExecBase;

/* functions */
void system_call(command)
STRPTR command;
{
BPTR out = 0L;

  if (stdout) out = stdout;

  Execute(command,0L,out);
}

SHORT system_version()
{
  return (SHORT)(AbsExecBase->LibNode.lib_Version);
}
