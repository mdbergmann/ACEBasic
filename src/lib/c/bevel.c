/*
** ACE run-time library module: bevel-box function.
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
**   Date: 20th,24th,30th June 1994
*/

#include <exec/types.h>
#include <intuition/intuition.h>
#include "lib_protos.h"

#define RAISED 		1L
#define RECESSED 	2L
#define STRGADBOX	3L

/* externals */
extern	struct RastPort *RPort;

/* functions */
void	BevelBox(style,y2,x2,y1,x1)
ULONG 	style,x1,y1,x2,y2;		
{
/*
** Render a 3D bevel-box in one of 3 styles.
*/
ULONG 	width,height;
BYTE	old_fgpen;

	if (y1 > y2 || x1 > x2 ||
	   (style != RAISED && 
	    style != RECESSED && 
	    style != STRGADBOX)) return;

	width  = x2-x1;
	height = y2-y1;

	old_fgpen = RPort->FgPen;

	if (style == RAISED)
	{
		/* raised 3D style */

		SetAPen(RPort,1L);
		Move(RPort,x2,y1); Draw(RPort,x2,y2);       /* rt side */
		Move(RPort,x2-1,y1); Draw(RPort,x2-1,y2-1); /* rt thickening */
		Move(RPort,x1,y2); Draw(RPort,x2,y2);	    /* bottom */	

		SetAPen(RPort,2L);
		Move(RPort,x1,y1); Draw(RPort,x1,y2);	    /* lt side */
		Move(RPort,x1+1,y1); Draw(RPort,x1+1,y2-1); /* lt thickening */
		Move(RPort,x1,y1); Draw(RPort,x2-1,y1);     /* top */	

		/* reset fgnd pen colour */
		SetAPen(RPort,old_fgpen);
	}
	else
	if (style == RECESSED)
	{
		/* recessed 3D style */

		SetAPen(RPort,2L);
		Move(RPort,x2,y1); Draw(RPort,x2,y2);	    /* rt side */
		Move(RPort,x2-1,y1); Draw(RPort,x2-1,y2-1); /* rt thickening */
		Move(RPort,x1,y2); Draw(RPort,x2,y2);	    /* bottom */	

		SetAPen(RPort,1L);
		Move(RPort,x1,y1); Draw(RPort,x1,y2);	    /* lt side */
		Move(RPort,x1+1,y1); Draw(RPort,x1+1,y2-1); /* lt thickening */
		Move(RPort,x1,y1); Draw(RPort,x2-1,y1);     /* top */	

		/* reset fgnd pen colour */
		SetAPen(RPort,old_fgpen);
	}
	else
	{
		/* new look 3D string gadget */

		BevelBox(RAISED,y2,x2,y1,x1);		
		BevelBox(RECESSED,y2-1,x2-2,y1+1,x1+2);		
	}
}
