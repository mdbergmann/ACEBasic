/* << ACE >>

   -- Amiga BASIC Compiler --

   ** Parser: control constructs **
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
	   6th,7th December 1992,
	   11th,12th,14th,15th,28th February 1993,
	   1st,3rd March 1993,
	   2nd,5th January 1994,
	   20th August 1994,
	   4th,9th September 1996
*/

#include "acedef.h"

/* locals */
static 	CODE	*option[255];

/* externals */
extern	int	sym;
extern	int	lastsym;
extern	int	obj;
extern	int	typ;
extern	int  	lev;
extern	int	storetype;
extern	char   	id[MAXIDSIZE]; 
extern	SYM	*curr_item;
extern	CODE	*curr_code;
extern	CODE	*exit_for_cx;
extern	CODE	*exit_while_cx;
extern	CODE	*exit_repeat_cx;
extern	int	addr[];
extern	BOOL	end_of_source;
extern	BOOL	have_equal;
extern	BOOL	have_lparen;
extern	char   	ut_id[MAXIDSIZE];

/* functions */

#define MAX_ELSEIF 32

void block_if(cx1)
CODE *cx1;
{
char labname[80],lablabel[80];
char endif_labname[80],endif_lablabel[80];
CODE *endif_jumps[MAX_ELSEIF];
CODE *cx_false;
CODE *cx[3];
int endif_count;
int exprtype;
int targettype;
int i;

 endif_count = 0;
 cx_false = cx1;

 /* statement block after THEN */
 insymbol();
 do
 {
  statement();
 }
 while ((sym != elsesym) && (sym != elseifsym) &&
        (sym != endsym) && (!end_of_source));

 /* process ELSEIF chain */
 while (sym == elseifsym)
 {
  /* jump to END IF after this block completes */
  gen("nop","  ","  ");
  if (endif_count < MAX_ELSEIF)
   endif_jumps[endif_count++] = curr_code;

  /* label for false condition from previous block */
  make_label(labname,lablabel);
  gen(lablabel,"  ","  ");
  change(cx_false,"jmp",labname,"  ");

  /* parse ELSEIF condition */
  insymbol();
  exprtype = expr();

  /* make sure it's a LONG */
  exprtype = make_integer(exprtype);
  targettype = longtype;
  gen_coerce_slots(cx, 3);
  coerce(&exprtype,&targettype,cx);

  if (sym != thensym) { _error(11); return; }

  /* generate condition test */
  gen("move.l","(sp)+","d0");
  gen_bool_test("d0");
  make_label(labname,lablabel);
  gen("bne.s",labname,"  ");
  gen("nop","  ","  ");
  cx_false = curr_code;
  gen(lablabel,"  ","  ");

  /* expect THEN followed by end of line */
  insymbol();
  if (sym != endofline) { _error(38); return; }

  /* parse ELSEIF block */
  insymbol();
  do
  {
   statement();
  }
  while ((sym != elsesym) && (sym != elseifsym) &&
         (sym != endsym) && (!end_of_source));
 }

 /* ELSE clause (optional) */
 if (sym == elsesym)
 {
  /* jump to END IF after THEN/ELSEIF block */
  gen("nop","  ","  ");
  if (endif_count < MAX_ELSEIF)
   endif_jumps[endif_count++] = curr_code;

  /* label for false condition */
  make_label(labname,lablabel);
  gen(lablabel,"  ","  ");
  change(cx_false,"jmp",labname,"  ");
  cx_false = NULL;

  /* parse ELSE block */
  insymbol();
  do
  {
   statement();
  }
  while ((sym != endsym) && (!end_of_source));
 }

 /* END IF */
 insymbol();
 if (sym == ifsym)
 {
  /* create END IF label */
  make_label(endif_labname,endif_lablabel);
  gen(endif_lablabel,"  ","  ");

  /* patch false-branch if no ELSE */
  if (cx_false != NULL)
   change(cx_false,"jmp",endif_labname,"  ");

  /* patch all end-of-block jumps */
  for (i=0;i<endif_count;i++)
   change(endif_jumps[i],"jmp",endif_labname,"  ");

  insymbol();
 }
 else _error(15);  /* END IF expected */
}   

void if_statement()
{
/* IF..THEN..ELSE..
   IF..GOTO..ELSE..
   IF..THEN..ELSE..END IF  [block IF]
*/
CODE *cx1,*cx2,*cx[3];
char labname1[80],lablabel1[80];
char labname2[80],lablabel2[80];
char labname3[80],lablabel3[80];
char labname4[80],lablabel4[80];
char buf[50],destbuf[3],idholder[50];
int  targettype=longtype;
int  i,oldobj,oldtyp;
int  exprtype;

 insymbol();
 exprtype=expr();

 /* make sure it's a LONG! */
 exprtype=make_integer(exprtype);
 gen_coerce_slots(cx, 3);
 coerce(&exprtype,&targettype,cx);

 if (exprtype == longtype)
 {
  if ((sym == thensym) || (sym == gotosym))
  {
   gen("move.l","(sp)+","d0");
   gen_bool_test("d0");
   make_label(labname1,lablabel1);
   gen("bne.s",labname1,"  ");
   gen("nop","  ","  ");  /* jump past THEN code section */
   cx1=curr_code;
   gen(lablabel1,"  ","  "); /* execute THEN code */

  if (sym == gotosym) 
     statement();  /* IF..GOTO */
  else  /* IF..THEN */ 
  {	
   /* block-if, implied GOTO or assignment statement? */   
   insymbol();
   if (sym == endofline) { block_if(cx1); return; } /* block IF statement */
   
   if (sym==ident || sym==shortconst || sym==longconst)  /* label? */
   {
     BOOL is_call = FALSE;

     /* check for function/sub/extfunc call in THEN clause */
     if (sym == ident)
     {
      char fn_chk[MAXIDSIZE], sub_chk[80], ext_chk[MAXIDSIZE+1];
      strcpy(fn_chk,id); remove_qualifier(fn_chk);
      strcpy(sub_chk,"_SUB_"); strcat(sub_chk,id);
      make_ext_name(ext_chk,ut_id);
      if (exist(fn_chk,function) || exist(sub_chk,subprogram) ||
          exist(ext_chk,extfunc))
      {
       statement();
       if (sym == colon) statement();
       is_call = TRUE;
      }
     }

     if (!is_call)
     {
     /* assume implied GOTO at first */
     if (sym != ident) make_label_from_linenum(sym,id);
     strcpy(buf,id);
     strcat(buf,":\0");

     if (!exist(buf,label))
        strcpy(destbuf,"* "); /* mark for later label check (see sym.c) */
     else
        strcpy(destbuf,"  "); /* it's a declared label */

     strcpy(idholder,id);  /* save info for possible "jmp" or assign */
     oldobj=obj;
     oldtyp=typ;

     insymbol();

     /* variable or array element or implicit branch? */
     if (lastsym != ident ||
        (lastsym == ident &&
         sym != equal && sym != lparen && sym != memberpointer))
     {
 	/* NOT an assignment statement */
	strcpy(id,idholder);  /* restore id */
    	gen("jmp",id,destbuf);
     }
     else
       if (lastsym == ident)
       {
	/* assignment */
	strcpy(id,idholder); /* restore info for assign() */
	obj=oldobj;
	typ=oldtyp;
	if (sym == equal) have_equal=TRUE;
	if (sym == lparen)
            if (!exist(id,array)) { _error(71); insymbol(); return; }
	else
 	    have_lparen=TRUE;
 	assign();
	have_lparen=FALSE;
	have_equal=FALSE;
        if (sym == colon) statement();  /* multi-statement */
       }
     } /* end if (!is_call) */
    }
    else
       /* not an ident or line number */
       {
        statement();
        if (sym == colon) statement();  /* multi-statement */
       }  
   } /* END THEN code */

   if (sym == elsesym)
   {
    gen("nop","  ","  ");  /* jump past ELSE code section */
    cx2=curr_code;

    /* execute ELSE code section if expression false */
    make_label(labname2,lablabel2);
    gen(lablabel2,"  ","  ");
    change(cx1,"jmp",labname2,"  ");
    
    insymbol();
    statement();
    if (sym == colon) statement();  /* multi-statement */

    /* unconditional branch after THEN */
    make_label(labname3,lablabel3);
    gen(lablabel3,"  ","  ");
    change(cx2,"jmp",labname3,"  ");
   }
   else
       {
 	make_label(labname4,lablabel4);
 	gen(lablabel4,"  ","  ");
 	change(cx1,"jmp",labname4,"  ");
       }
  }
   else _error(11);
 }
  else _error(4);
}   

void while_statement()
{
/* WHILE...WEND */
CODE *cx1,*cx2,*cx[3];
char labname1[80],lablabel1[80];
char labname2[80],lablabel2[80];
char labname3[80],lablabel3[80];
int  targettype=longtype;
int  i;
int  exprtype;

 make_label(labname1,lablabel1);
 gen(lablabel1,"  ","  ");
 cx1=curr_code;
 
 insymbol();
 exprtype=expr();

 /* make sure it's a LONG! */
 exprtype=make_integer(exprtype);
 gen_coerce_slots(cx, 3);
 coerce(&exprtype,&targettype,cx);  /* cx necessary if change from SHORT */

 if (exprtype == longtype)
 {
  gen("move.l","(sp)+","d0");
  gen_bool_test("d0");
  make_label(labname2,lablabel2);
  gen("bne.s",labname2,"  ");
  gen("nop","  ","  ");  /* jump out of loop when condition is FALSE */
  cx2=curr_code;
  gen(lablabel2,"  ","  ");  

  while ((sym != wendsym) && (!end_of_source)) statement();

  if (sym != wendsym) _error(12);

  check_for_event();

  gen("jmp",labname1,"  ");

  make_label(labname3,lablabel3);
  gen(lablabel3,"  ","  ");
  change(cx2,"jmp",labname3,"  ");

  /* EXIT WHILE branch code pointer non-NULL? */
  if (exit_while_cx)
  {
   change(exit_while_cx,"jmp",labname3,"  ");
   exit_while_cx = NULL;
  }
 }
 else _error(4);

 insymbol();
}

void repeat_statement()
{
/* REPEAT...UNTIL */
char labname1[80],lablabel1[80];
char labname2[80],lablabel2[80];
int  exprtype;

 make_label(labname1,lablabel1);
 gen(lablabel1,"  ","  ");

 insymbol();
 while ((sym != untilsym) && (!end_of_source)) statement();

 /* UNTIL condition */
 if (sym == untilsym)
 {
  check_for_event();
  insymbol();
  exprtype = make_integer(expr());
  if (exprtype == shorttype) { make_long(); exprtype=longtype; }

  if (exprtype == longtype)
  {
   gen("move.l","(sp)+","d0");
   gen_bool_test("d0");
   make_label(labname2,lablabel2);
   gen("bne.s",labname2,"  ");
   gen("jmp",labname1,"  ");	/* loop until condition is TRUE */
   gen(lablabel2,"  ","  ");

   /* EXIT REPEAT branch code pointer non-NULL? */
   if (exit_repeat_cx)
   {
    change(exit_repeat_cx,"jmp",labname2,"  ");
    exit_repeat_cx = NULL;
   }
  }
  else _error(4);
 }
 else _error(51);
}

void case_statement()
{
/* CASE...END CASE */
CODE  *cx;
CODE  *case_ptr[MAXCASES];
char  labname1[80],lablabel1[80];
char  labname2[80],lablabel2[80];
char  case_end_labname[80],case_end_lablabel[80];
SHORT casecount=0;
int   exprtype=undefined;
SHORT i;

 insymbol();
 while (sym == endofline) insymbol(); /* skip blank line(s) */
 
 do
 {
  exprtype = make_integer(expr());
  if (exprtype == shorttype) { make_long(); exprtype=longtype; }

  if (sym == colon) 
  {
   insymbol();
   
   if (exprtype == longtype || exprtype == atomtype)
   {
    gen("move.l","(sp)+","d0");
    gen_bool_test("d0");
    make_label(labname1,lablabel1);
    gen("bne.s",labname1,"  ");
    gen("nop","  ","  ");	/* try next case */
    cx = curr_code;
    gen(lablabel1,"  ","  ");   /* execute code for THIS case */

    statement();
    if (sym == colon) statement(); /* multi-statement */

    gen("jmp","  ","  ");
    case_ptr[casecount++] = curr_code; /* branch to end of CASE */

    /* label for next case */
    make_label(labname2,lablabel2);
    gen(lablabel2,"  ","  ");
    change(cx,"jmp",labname2,"  ");
   }
   else _error(4); /* type mismatch */
  }
  else _error(24); /* colon expected */

  while (sym == endofline) insymbol(); /* skip empty line(s) */
 }
 while ((exprtype == longtype || exprtype == atomtype) && (sym != endsym) &&
        (casecount < MAXCASES) && (!end_of_source));

 /* END CASE */
 if (sym != endsym) 
    _error(52);
 else 
 {
  insymbol();
  if (sym != casesym)
     _error(52);
  else
  {
   make_label(case_end_labname,case_end_lablabel);
   gen(case_end_lablabel,"  ","  ");
   for (i=0;i<casecount;i++) change(case_ptr[i],"jmp",case_end_labname,"  ");
   insymbol();
  }
 }
}

void typecase_statement()
{
/*
** TYPECASE <classobj_variable>
**   CASE <ClassName>
**     ...statements...
**   CASE ELSE
**     ...statements...
** END TYPECASE
*/
SYM   *tc_item;
SYM   *saved_classdef;
SYM   *case_classdef;
CODE  *end_jumps[MAXCASES];
char  addrbuf[40], tempbuf[40];
char  hashbuf[40];
char  next_name[80], next_label[80];
char  end_name[80], end_label[80];
SHORT casecount = 0;
LONG  hash;

 /* expect identifier after TYPECASE */
 insymbol();
 if (sym != ident)
    { _error(98); return; }

 /* must be a classobj */
 if (!exist(id, classobj))
    { _error(98); return; }

 tc_item = curr_item;
 saved_classdef = tc_item->other;

 /* allocate a temp frame slot for the descriptor pointer */
 addr[lev] += 4;
 gen_frame_addr(addr[lev], tempbuf);

 /* load descriptor pointer into temp:
    1) get BSS address from frame slot
    2) read descriptor pointer from offset 0 of BSS data */
 gen_frame_addr(tc_item->address, addrbuf);
 gen("movea.l", addrbuf, "a0");
 if (tc_item->shared && lev == ONE)
    gen("movea.l", "(a0)", "a0");  /* shared: extra indirection */
 gen("move.l", "(a0)", tempbuf);   /* descriptor ptr -> temp */

 insymbol();
 while (sym == endofline) insymbol(); /* skip blank lines */

 /* loop over CASE branches */
 while (sym == casesym && casecount < MAXCASES && !end_of_source)
 {
  insymbol();

  if (sym == elsesym)
  {
   /* CASE ELSE */
   insymbol();
   while (sym == endofline) insymbol();

   /* parse statements until END */
   while (sym != endsym && !end_of_source)
    statement();

   /* jump to END TYPECASE */
   gen("jmp", "  ", "  ");
   end_jumps[casecount++] = curr_code;
   break; /* CASE ELSE must be last */
  }
  else
  if (sym == ident)
  {
   /* CASE ClassName */
   if (!exist(id, classdef))
      { _error(99); insymbol(); continue; }

   case_classdef = curr_item;
   hash = case_classdef->numconst.longnum;

   /* emit ISA check */
   gen("movea.l", tempbuf, "a0");
   sprintf(hashbuf, "#$%lx", (unsigned long)hash);
   gen("move.l", hashbuf, "d0");
   enter_XREF("_isa_check");
   gen("jsr", "_isa_check", "  ");
   gen_bool_test("d0");
   make_label(next_name, next_label);
   gen("beq", next_name, "  ");

   /* TYPE NARROWING: swap classdef pointer */
   tc_item->other = case_classdef;

   insymbol();
   while (sym == endofline) insymbol();

   /* parse statements until next CASE or END */
   while (sym != casesym && sym != endsym && !end_of_source)
    statement();

   /* RESTORE original classdef */
   tc_item->other = saved_classdef;

   /* jump to END TYPECASE */
   gen("jmp", "  ", "  ");
   end_jumps[casecount++] = curr_code;

   /* label for next CASE */
   gen(next_label, "  ", "  ");
  }
  else
  {
   _error(99);
   insymbol();
  }

  while (sym == endofline) insymbol(); /* skip blank lines */
 }

 if (casecount >= MAXCASES) _error(101);

 /* END TYPECASE */
 if (sym != endsym)
    _error(100);
 else
 {
  insymbol();
  if (sym != typecasesym)
     _error(100);
  else
  {
   make_label(end_name, end_label);
   gen(end_label, "  ", "  ");

   /* patch all end jumps */
   {
    SHORT i;
    for (i = 0; i < casecount; i++)
     change(end_jumps[i], "jmp", end_name, "  ");
   }

   insymbol();
  }
 }
}

static void gen_for_condition(countertype, cntbuf, limbuf, stpbuf, cx1_out, cx2_out)
int countertype;
char *cntbuf, *limbuf, *stpbuf;
CODE **cx1_out, **cx2_out;
{
char labname2[80],lablabel2[80];
char labname3[80],lablabel3[80];

    if (countertype == shorttype)
    {
     gen("move.w",cntbuf,"d0");   /* counter */
     gen("move.w",limbuf,"d1");   /* limit */
     gen("cmpi.w","#0",stpbuf);
     make_label(labname2,lablabel2);
     gen("blt",labname2,"  ");
     gen("cmp.w","d1","d0");
     gen("bgt","  ","  ");	  /* if STEP +ve -> counter>limit? */
     *cx1_out=curr_code;
     make_label(labname3,lablabel3); /* don't want to do -ve step test too! */
     gen("jmp",labname3,"  ");
     gen(lablabel2,"  ","  ");
     gen("cmp.w","d1","d0");
     gen("blt","  ","  ");      /* if STEP -ve -> counter<limit? */
     *cx2_out=curr_code;
     gen(lablabel3,"  ","  ");    /* label for bypassing -ve step test */
    }
    else
    if (countertype == longtype)
    {
     gen("move.l",cntbuf,"d0");   /* counter */
     gen("move.l",limbuf,"d1");   /* limit */
     gen_bool_test(stpbuf);
     make_label(labname2,lablabel2);
     gen("blt",labname2,"  ");
     gen("cmp.l","d1","d0");
     gen("bgt","  ","  ");	  /* if STEP +ve -> counter>limit? */
     *cx1_out=curr_code;
     make_label(labname3,lablabel3); /* don't want to do -ve step test too! */
     gen("jmp",labname3,"  ");
     gen(lablabel2,"  ","  ");
     gen("cmp.l","d1","d0");
     gen("blt","  ","  ");      /* if STEP -ve -> counter<limit? */
     *cx2_out=curr_code;
     gen(lablabel3,"  ","  ");    /* label for bypassing -ve step test */
   }
    else
    if (countertype == singletype)
    {
     gen("moveq","#0","d1");
     gen("move.l",stpbuf,"d0");   /* d0 < d1? (where d1=0) */
     gen_float_call("_LVOIEEESPCmp");
     make_label(labname2,lablabel2);
     gen("blt",labname2,"  ");  /* test result of float Cmp above */
     gen("move.l",cntbuf,"d0");   /* counter */
     gen("move.l",limbuf,"d1");   /* limit */
     gen_float_call("_LVOIEEESPCmp");
     gen("bgt","  ","  ");	  /* if STEP +ve -> counter>limit? */
     *cx1_out=curr_code;
     make_label(labname3,lablabel3); /* don't want to do -ve step test too! */
     gen("jmp",labname3,"  ");
     gen(lablabel2,"  ","  ");
     gen("move.l",cntbuf,"d0");   /* counter */
     gen("move.l",limbuf,"d1");   /* limit */
     gen_float_call("_LVOIEEESPCmp");
     gen("blt","  ","  ");      /* if STEP -ve -> counter<limit? */
     *cx2_out=curr_code;
     gen(lablabel3,"  ","  ");    /* label for bypassing -ve step test */
    }
}

static void gen_for_increment(steptype, stpbuf, cntbuf, counteraddr)
int steptype;
char *stpbuf, *cntbuf, *counteraddr;
{
    switch(steptype)
    {
     case shorttype  : 	gen("move.w",stpbuf,"d0");
		     	gen("add.w","d0",counteraddr);
			break;
     case longtype   : 	gen("move.l",stpbuf,"d0");
		     	gen("add.l","d0",counteraddr);
			break;
     case singletype :  gen("move.l",stpbuf,"d0");
			gen("move.l",cntbuf,"d1");
			gen_float_call("_LVOIEEESPAdd");
			gen("move.l","d0",counteraddr);
			break;
    }
}

int for_assign(addr)
char *addr;
{
char numbuf[80];
SYM  *storage_item;
int  exprtype;
 
 /* does it exist? */
 if (!exist(id,obj)) 
    enter(id,typ,obj,0);

 storage_item = curr_item;

 /* don't allow a shared variable to be the index */
 if (storage_item->shared) { _error(70); insymbol(); return(undefined); }

 /* assign it */
 insymbol(); 
 if (sym == equal) 
 { 
  insymbol(); 
  exprtype = expr();

  /* can't use a stringtype! */
  if (exprtype == stringtype) { _error(4); return(undefined); }
  /* expression not successfully parsed */
  if (exprtype == undefined) { _error(0); return(undefined); } 

  storetype = assign_coerce(storage_item->type,exprtype);
  if (storetype == notype) 
     _error(4);   /* type mismatch */
  else
     {
      /* get address of object */
      gen_frame_addr(storage_item->address,addr);

      gen_pop(storage_item->type, addr);
     }
 } 
 else _error(5); /* '=' expected */
 return(storage_item->type);  /* -> type for WHOLE for..next statement */
}

void for_statement()
{
/* FOR variable=x to y [STEP [+|-]z]
       Statement Block
   NEXT [variable]
*/
CODE *cx1,*cx2;
char labname1[80],lablabel1[80];
char labname3[80],lablabel3[80];
char counteraddr[10],limitaddr[10],stepaddr[10];
char for_id[50],cntbuf[10],limbuf[10],stpbuf[10];
int  countertype,limittype,steptype;

 /* counter */
 insymbol();
 if (sym != ident) { _error(7); return; }
 strcpy(for_id,id);
 countertype=for_assign(counteraddr);

 if (countertype == undefined) return;
 else
 {
  if (sym == tosym)
  {
   /* limit */
   insymbol();
   limittype=expr();
   limittype=assign_coerce(countertype,limittype);
   if (limittype == notype) { _error(4); return; }
   if (limittype == shorttype)
      strcpy(limitaddr,"2(sp)");
   else
      strcpy(limitaddr,"4(sp)");
   if (sym == stepsym)
   {
    /* step */
    insymbol();
    steptype=expr();
    steptype=assign_coerce(countertype,steptype);
    if (steptype == notype) { _error(4); return; }
   }
   else
   {
    switch(countertype)   /* default step = 1 */
    {
     case shorttype  : gen("move.w","#1","-(sp)"); break;
     case longtype   : gen("move.l","#1","-(sp)"); break;
     case singletype : gen("move.l","#$3F800000","-(sp)"); break;  /* IEEE 1.0 */
    }
    steptype=countertype;
   }
   strcpy(stepaddr,"(sp)");  /* step is on stack top */

    /* top of for..next loop */
    make_label(labname1,lablabel1);
    gen(lablabel1,"  ","  ");
    
    /* compare start & limit values */
    strcpy(cntbuf,counteraddr);
    strcpy(limbuf,limitaddr);
    strcpy(stpbuf,stepaddr);
   
    gen_for_condition(countertype, cntbuf, limbuf, stpbuf, &cx1, &cx2);

    /* statement block */
    while ((sym != nextsym) && (!end_of_source)) statement();

    if (sym != nextsym) { _error(17); return; }

    /* NEXT -- legally followed by ident, colon or eoln! */
    insymbol();
    if (sym == ident)
    {
     if (strcmp(id,for_id) != 0) { _error(17); insymbol(); return; }
    }
    else
        if ((sym != endofline) && (sym != colon)) 
           { _error(17); insymbol(); return; } 

    if (sym != colon) insymbol();   /* return this sym to statement */

    /* counter=counter+step */
    gen_for_increment(steptype, stpbuf, cntbuf, counteraddr);

    check_for_event();

    gen("jmp",labname1,"  ");  /* back to top of loop */

    make_label(labname3,lablabel3);
    gen(lablabel3,"  ","  ");

    /* POP the step & limit from stack */
    if (countertype == shorttype)
       gen_stack_cleanup(4);
    else
       gen_stack_cleanup(8);

    change(cx1,"bgt",labname3,"  ");
    change(cx2,"blt",labname3,"  ");

    /* EXIT FOR branch code pointer non-NULL? */
    if (exit_for_cx) 
    {
	change(exit_for_cx,"jmp",labname3,"  ");
	exit_for_cx = NULL;
    }
   }
  }
}

void on_branch()
{
char numbuf[40];
char lab[80],lablabel[80];
int  branch;
int  btype;
long i,opt=0;

/* ON <integer-expression> GOTO | GOSUB <label> | <line> */

 btype=expr();
 if (btype == stringtype) _error(4);
 else
 {
  if (make_integer(btype) == shorttype) make_long();  /* on stack */

  if (sym != gotosym && sym != gosubsym) _error(56);
  else
  { 
   branch = sym;  /* GOTO or GOSUB */

   do
   {
    insymbol();
    /* label or line-number? */
    if (sym != ident && sym != shortconst && sym != longconst)
       _error(57); 
    else   
    {
     if (sym != ident) make_label_from_linenum(sym,id);

     opt++;

     sprintf(numbuf,"#%ld",opt);
     gen("cmpi.l",numbuf,"(sp)");
     make_label(lab,lablabel);
     gen("bne.s",lab,"  ");  /* is opt equal to value on stack? */

     gen_stack_cleanup(4);  /* remove value from stack before branch */

     switch(branch)
     {
      case gotosym  : gen_branch("jmp",id); 
		      break;

      case gosubsym : gen_branch("jsr",id);
		      gen("nop","  ","  ");  /* jump to end of choices */
		      option[opt-1] = curr_code;
		      break;
     }

     gen(lablabel,"  ","  ");
    }

    insymbol();
   }
   while (sym == comma);
  }

  /* if ON..GOSUB -> branch to end of all choices after GOSUB */
  if (branch == gosubsym && opt > 0) 
     for (i=0;i<opt;i++) change(option[i],"jmp",lab,"  ");
 }
}

void block_statement()
{
/*
** BLOCK..END BLOCK
*/
	insymbol(); 
	while (sym == endofline) insymbol(); /* skip blank line(s) */	

	while ((sym != endsym) && (!end_of_source)) statement();

	if (sym != endsym) 
    		_error(80);
 	else 
 	{
  		insymbol();
  		if (sym != blocksym) 
			_error(80);
		else
			insymbol();
	}
}
