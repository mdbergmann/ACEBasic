/*
** <<ACE>>
**
** Amiga BASIC Compiler **
**
** Parser: screens **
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
**   Date: 16th February 1994 (code removed from statement.c)
*/

#include "acedef.h"

/* external */
extern	int	sym;

/* functions */
void	screen()
{
/*
** SCREEN [CLOSE|FORWARD|BACK]
*/
int	rword,stype;

  insymbol();

  /* SCREEN CLOSE screen-id */
  if (sym == closesym) 
  {
   insymbol();
   make_sure_short(expr()); /* screen-id */
   gen("move.w","(sp)+","d0");
   gen_rt_call("_closescreen");
   enter_XREF("_IntuitionBase");
  }
  else
  /* SCREEN FORWARD|BACK screen-id */
  if (sym == forwardsym || sym == backsym)
  {
	rword = sym;

	insymbol();
	stype = expr();
	if (stype == stringtype)
		_error(4);
	else
	{
		/* screen-id */
		make_sure_short(stype);
		gen("move.w","(sp)+","d0");

		/* forward or back? */
		switch(rword)
		{
			case forwardsym : gen("move.w","#1","d1"); break;
			case backsym 	: gen("move.w","#2","d1"); break;
		}

		gen_rt_call("_change_screen_depth");
		enter_XREF("_IntuitionBase");
	}
  }
  else
  /* SCREEN screen-id,width,height,colors,mode */
  {
   /* open a screen */
   make_sure_short(expr()); /* screen-id */
   if (sym != comma) _error(16);
   else
   {
    insymbol();
    make_sure_short(expr()); /* width */
    if (sym != comma) _error(16);
    else
    {
     insymbol();
     make_sure_short(expr()); /* height */
     if (sym != comma) _error(16);
     else
     {
      insymbol();
      make_sure_short(expr()); /* depth */
      if (sym != comma) _error(16);
      else
      {
       insymbol();
       make_sure_short(expr()); /* mode */
       
       /* pop parameters */
       gen("move.w","(sp)+","d4"); /* mode */
       gen("move.w","(sp)+","d3"); /* depth */
       gen("move.w","(sp)+","d2"); /* height */
       gen("move.w","(sp)+","d1"); /* width */
       gen("move.w","(sp)+","d0"); /* screen-id (1-9) */

       /* open the screen */
       gen_rt_call("_openscreen");
       enter_XREF("_GfxBase");
      }
     }
    }
   }
  }
}
