/*
** ACE linked library module: Intuition event trapping functions.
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
** The purpose of the functions in this module is to centralise
** Intuition message handling for use by ACE event trapping code.
** 
** This amounts to putting a layer between raw Intuition message 
** handling functions (GetMsg() and ReplyMsg()) and ACE.
**
** Author: David J Benn
**   Date: 12th,17th,18th,24th,26th July 1994
*/

#include <intuition/intuition.h>
#include "lib_protos.h"

/* types */
typedef	struct IntuiInfoStruct {
	ULONG 	Class;
	USHORT 	Code;
	USHORT	GadgetID;
} IntuiInfo;
 
/* globals */
static 	IntuiInfo IntuiEvent;
static 	IntuiInfo *the_event = NULL;

/* functions */
IntuiInfo *GetIntuiEvent(UserPort)
struct	MsgPort *UserPort;
{
struct 	IntuiMessage *msg;
struct	Gadget *GadPtr;
/*
** Return latest relevant Intuition message info'.
*/
	/* 
	** Attempt to retrieve a message from the IDCMP.
	*/
	msg = (struct IntuiMessage *)GetMsg(UserPort); 
	
	/*
	** If not NULL, determine nature of message and obtain
	** appropriate information, ignoring IntuiTicks.
	*/ 
	if (msg != NULL)
	{
		if (msg->Class != INTUITICKS)
		{
			/*
			** Fill IntuiInfo structure.
			*/	
			IntuiEvent.Class = msg->Class;

			if (msg->Class & GADGETUP)
			{
				/*
				** Info' for gadget events. 
				*/
				GadPtr = (struct Gadget *)msg->IAddress;
				IntuiEvent.GadgetID = GadPtr->GadgetID; 
			}
			else		
				/*
				** Info' for all other events.
				*/
				IntuiEvent.Code = msg->Code;
			
			/*
			** Point to the info'. 
			*/
			the_event = &IntuiEvent;			
		}	

		/*
		** Make sure we reply to each message once 
		** and _only_ once.
		*/
		ReplyMsg(msg);
	}

	/*
	** Return whatever message we now have (may be NULL).
	*/
	return(the_event);
}

void	ClearIntuiEvent()
{
/*
** If IntuiEvent has been matched by an event
** trapping test routine, make the_event NULL.
*/
	the_event = NULL;
}
