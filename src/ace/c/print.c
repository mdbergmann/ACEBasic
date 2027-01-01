/* << ACE >>

   -- Amiga BASIC Compiler --

   ** Parser: standard output and screen printing code **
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
     Date: 26th October-30th November, 1st-13th December 1991,
	   14th,20th-27th January 1992, 
           2nd-17th, 21st-29th February 1992, 
	   1st,13th,14th,22nd,23rd March 1992,
	   21st,22nd April 1992,
	   2nd,3rd,11th,15th,16th May 1992,
	   7th,8th,9th,11th,13th,14th,28th,29th,30th June 1992,
	   2nd-8th,14th-19th,26th-29th July 1992,
	   1st-3rd,7th,8th,9th August 1992,
	   6th,7th,13th December 1992,
	   6th January 1993,
	   18th February 1993,
	   10th,11th,31st October 1993,
	   14th,15th December 1993,
	   2nd January 1994
*/

#include "acedef.h"

#define QUN_CODE 3

/* externals */
extern	int	sym;
extern	int	lastsym;
extern	int	obj;
extern	BOOL	end_of_source;
extern	BOOL	dosused;
extern	int  	fstrcount;

/* functions */
void gen_printcode(code)
int code;
{
 switch(code)
 {
  /* LF */
  case LF_CODE : 	gen("move.l","#0","-(sp)");
		 	break;
  /* TAB */
  case TAB_CODE :  	gen("move.l","#1","-(sp)");
			break;
  /* SPACE */
  case SPACE_CODE :	gen("move.l","#2","-(sp)");
			break;  
  /* QUN */
  case QUN_CODE :	gen("move.l","#3","-(sp)");
			break;	
 }

 /* call function */
 gen_rt_call("_Ucodeprint");
 gen_stack_cleanup(4);
}

void print_statement()
{
/* - Print expression(s) to a DOS or Intuition window.
   - Expressions can be separated by spaces, commas or semicolons.
   - Text is clipped at the right edge of an Intuition window, but
     wraps around in a DOS window. The former is in line with AmigaBASIC.
   - Both window-types scroll text when the bottom is reached.
*/  
int exprtype,arguments=0;

enter_XREF("_GfxBase"); 

do
{
 if (sym != ident && !strfunc() && !numfunc() && !factorfunc() &&
     obj != constant) 
    insymbol();  /* ident/func/literal after space or as first parameter */

 /* PRINT# ? */
 if (sym == hash && (lastsym == printsym || lastsym == question)) return;

 /* end of line, multi-statement, ";", "," ELSE or comment 
    after PRINT command word? -> don't proceed to expr! */
 if ((sym == endofline) || (sym == colon) || (sym == apostrophe) || 
     (sym == semicolon) || (sym == comma) || (sym == elsesym) ||
     (end_of_source))
 {
  if (sym == comma) gen_printcode(TAB_CODE);
  else
  if ((arguments == 0) && (sym != semicolon)) 
     gen_printcode(LF_CODE);  /* PRINT with no args */ 

  if (sym != colon && sym != elsesym) 
     insymbol();  /* leave colon for multi-statement 
		     in statement() or leave ELSE for if_statement() */
  return;
 }

  /* get an expression */
  exprtype = expr();
   
  if (exprtype == undefined) { _error(0); return; } /* illegal syms? */

  switch(exprtype)
  {
   case shorttype :  make_long();
		     gen_rt_call("_Ushortprint");
		     gen_stack_cleanup(4);
		     break;

   case longtype :   gen_rt_call("_Ulongprint");
		     gen_stack_cleanup(4);
		     break;

   case singletype : gen_rt_call("_Usingleprint");
		     gen_stack_cleanup(4);
		     break;

   case stringtype : gen_rt_call("_Ustringprint");
		     gen_stack_cleanup(4);
		     break;

   case atomtype :   gen_rt_call("_Ulongprint");
		     gen_stack_cleanup(4);
		     break;
  }

  if (exprtype != stringtype) gen_printcode(SPACE_CODE); /* trailing space
							    for any number */
  arguments++;

  if (sym == comma) gen_printcode(TAB_CODE);

 }
 while ((sym == comma) || (sym == semicolon) || (sym == ident) ||
	strfunc() || numfunc() || factorfunc() || obj == constant);

 /* no comma or semicolon at end of PRINT -> LF */
 gen_printcode(LF_CODE);

 /* need mathieeesingbas.library for _Usingleprint and
    _beep if called by _Ustringprint.
 */
 enter_XREF("_MathBase");
}  

void gen_printscode(code)
int code;
{
 switch(code)
 {
  /* LF */
  case LF_CODE : 	gen_rt_call("_printsLF");
		 	break;
  /* TAB */
  case TAB_CODE :  	gen_rt_call("_printsTAB");
			break;
  /* SPACE */
  case SPACE_CODE :	gen_rt_call("_printsSPC");
			break;
 }
}

void prints_statement()
{
/* - print expression(s) to current rastport (intended for screens or
     Intuition windows).
   - expressions can be separated by spaces, commas or semicolons which
     have the same effect as in the PRINT statement.
*/  
int exprtype,arguments=0;

enter_XREF("_GfxBase"); 

do
{
 if (sym != ident && !strfunc() && !numfunc() && !factorfunc() &&
     obj != constant) 
    insymbol();  /* ident/func/literal after space or as first parameter */

 /* end of line, multi-statement, ";", "," ELSE or comment 
    after PRINTS command word? -> don't proceed to expr! */
 if ((sym == endofline) || (sym == colon) || (sym == apostrophe) || 
     (sym == semicolon) || (sym == comma) || (sym == elsesym) ||
     (end_of_source))
 {
  if (sym == comma) gen_printscode(TAB_CODE);
  else
  if ((arguments == 0) && (sym != semicolon)) 
     gen_printscode(LF_CODE);  /* PRINTS with no args */ 

  if (sym != colon && sym != elsesym) 
     insymbol();  /* leave colon for multi-statement 
		     in statement() or leave ELSE for if_statement() */
  return;
 }

  /* get an expression */
  exprtype = expr();
   
  if (exprtype == undefined) { _error(0); return; } /* illegal syms? */

  switch(exprtype)
  {
   case shorttype :  gen("move.w","(sp)+","d0");
		     gen_rt_call("_shortprints");
		     break;

   case longtype :   gen("move.l","(sp)+","d0");  
		     gen_rt_call("_longprints");
		     break;

   case singletype : gen("move.l","(sp)+","d0");
		     gen_rt_call("_singleprints");
		     enter_XREF("_MathBase");
		     break;

   case stringtype : gen("movea.l","(sp)+","a0");
		     gen_rt_call("_stringprints");
		     break;
  }

  if (exprtype != stringtype) gen_printscode(SPACE_CODE); /* trailing space
							     for any number */
  arguments++;

  if (sym == comma) gen_printscode(TAB_CODE);
   
 }
 while ((sym == comma) || (sym == semicolon) || (sym == ident) ||
	strfunc() || numfunc() || factorfunc() || obj == constant);  

 /* no comma or semicolon at end of PRINTS -> LF */
 gen_printscode(LF_CODE);
}  
