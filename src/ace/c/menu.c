/* << ACE >>

   -- Amiga BASIC Compiler --

   ** Parser: menu functions **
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

   Author: David J Benn
     Date: 9th,10th November 1993,
	   13th January 1994
*/

#include "acedef.h"

/* externals */
extern	int	sym;
extern	int	lastsym;

/* functions */
void clear_menu()
{
/* MENU CLEAR */

	insymbol();
	
	gen_rt_call("_ClearMenu");
 	enter_XREF("_IntuitionBase");
}

void wait_menu()
{
/* MENU WAIT */
	
	insymbol();

	gen_rt_call("_WaitMenu");
}

void menu()
{
/* MENU menu-id,item-id,state[,title-string[,command-key]]
   MENU WAIT menu-id
   MENU CLEAR
   MENU ON | OFF | STOP
*/
int  mtype;

	insymbol();
	
	if (sym == onsym || sym == offsym || sym == stopsym)
		change_event_trapping_status(lastsym);
	else
	if (sym == clearsym)
		clear_menu();
	else
        if (sym == waitsym)
		wait_menu();
	else
	{
	 	if (make_integer(expr()) == shorttype) 
			make_long();  /* menu-id */
	
	 	if (sym != comma) _error(16);
	 	else
	 	{
	 		insymbol();
	  		if (make_integer(expr()) == shorttype) 
		    		make_long();  /* item-id */
 	 
			if (sym != comma) _error(16);
			else
			{
				insymbol();
	  			if (make_integer(expr()) == shorttype) 
		    			make_long();  /* state */

				if (sym != comma)
				{ 
					gen_rt_call("_ChangeMenuState");
					gen_stack_cleanup(12);	
					return;	
				}
			}
	 	}

		if (sym != comma) _error(16);
		else
		{
			insymbol();
			mtype = expr();	

			if (mtype != stringtype) _error(4); /* title-string */
		}

		if (sym == comma)
		{
			insymbol();
			mtype = expr();
			
			if (mtype != stringtype) _error(4);
		}
		else
			gen("move.l","#0","-(sp)");	/* command-key */

	 /* call function */
	 gen_rt_call("_ModifyMenu");
	 gen_stack_cleanup(20);
 	 enter_XREF("_IntuitionBase");
 	 enter_XREF("_GfxBase");
	}
}
