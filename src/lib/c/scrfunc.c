/*
** ACE run-time library module: SCREEN(n) function.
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
**   Date: 28th August 1994
*/

#include <exec/types.h>
#include <intuition/intuition.h>

/* externals */
extern	struct Window *Wdw;	
extern	struct Screen *Scrn;
extern	struct RastPort *RPort;
extern	struct ViewPort *ViewPort;

/* functions */
LONG screenfunc(n)
LONG n;
{
/* 
** Return information about active screen/current output window (0,2).
*/

	switch(n)
	{
		case 0L :	return (LONG)Wdw;
		case 1L :	return (LONG)Scrn;
		case 2L :	return (LONG)RPort;
		case 3L :	return (LONG)ViewPort;
		case 4L :	return (LONG)&(Scrn->BitMap);
		case 5L :	return (LONG)Scrn->RastPort.Font->tf_XSize;
		case 6L :	return (LONG)Scrn->RastPort.Font->tf_YSize;
		default: 	return 0L;
				break;
	}
}
