/* << ACE >>

   -- Amiga BASIC Compiler --

   ** Parser: Expression code **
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
	   6th,7th,21st December 1992,
	   28th February 1993,
	   12th June 1993,
	   12th,29th July 1994,
	   5th,6th November 1995
*/

#include "acedef.h"

/* externals */
extern	int	sym;
extern	int	factype;
extern	int	negtype;
extern	int	prodtype;
extern	int	idivtype;
extern	int	modtype;
extern	int	simptype;
extern	int	nottype;
extern	int	andtype;
extern	int	ortype;
extern	int	eqvtype;
extern	BOOL	cpu020_opt;
extern	int	labelcount;
extern	char	tempstrname[80];

/* functions */
BOOL coerce(typ1,typ2,cx)
int  *typ1;
int  *typ2;
CODE *cx[];
{
 if ((*typ1 == stringtype) && (*typ2 != stringtype)) return(FALSE);
 else
 if ((*typ2 == stringtype) && (*typ1 != stringtype)) return(FALSE);
 else
 if ((*typ1 == atomtype) && (*typ2 != atomtype)) return(FALSE);
 else
 if ((*typ2 == atomtype) && (*typ1 != atomtype)) return(FALSE);
 else
 if (((*typ1 == shorttype) || (*typ1 == longtype)) && (*typ2 == singletype))
 {
  change_Flt(*typ1,cx);
  *typ1=singletype;
  return(TRUE);
 }
 else
 if (((*typ2 == shorttype) || (*typ2 == longtype)) && (*typ1 == singletype))
 {
  gen_Flt(*typ2);
  *typ2=singletype;
  return(TRUE);
 }
 else
 if ((*typ1 == shorttype) && (*typ2 == longtype)) 
 {
  change(cx[0],"move.w","(sp)+","d0");
  change(cx[1],"ext.l","d0","  ");
  change(cx[2],"move.l","d0","-(sp)");
  *typ1=longtype;
  return(TRUE);
 }
 else
 if ((*typ2 == shorttype) && (*typ1 == longtype)) 
 {
  gen("move.w","(sp)+","d0");
  gen_ext_to_long(FALSE, "d0");
  gen("move.l","d0","-(sp)");
  *typ2=longtype;
  return(TRUE);
 }
 else
     return(TRUE); /* both shorttype, longtype or singletype OR notype! */
}

void make_short()
{
 gen("move.l","(sp)+","d0");
 gen("move.w","d0","-(sp)");
}

void make_long()
{
 gen("move.w","(sp)+","d0");
 gen_ext_to_long(FALSE, "d0");
 gen("move.l","d0","-(sp)");
}

int ptr_term()
{
/* pointer operators -- higher precedence
   than unary negation and exponentiation. */

int  localtype,op;
BOOL dereference=FALSE;

  if (sym == shortpointer || sym == longpointer || sym == singlepointer)
  {
   op=sym;
   dereference=TRUE;
   insymbol();
  }
  
  localtype=factor();

  if (dereference)
  {
   if (localtype != longtype)
   {
    _error(4);
    localtype=undefined;
   }
   else
   {
    /* store address into a0 */
    gen("move.l","(sp)+","a0");

    /* get value at address in a0 */    
    switch(op)
    {
     /* *%<address> */	
     case shortpointer : gen("move.w","(a0)","-(sp)");
 		         localtype=shorttype;
		         break;

     /* *&<address> */	
     case longpointer  : gen("move.l","(a0)","-(sp)");
		         localtype=longtype;
		         break;

     /* *!<address> */	
     case singlepointer :gen("move.l","(a0)","-(sp)");
		         localtype=singletype;
		         break;
    }
   }
  }
  
 return(localtype);
}

int expterm()
{
/* exponentiation -> ALWAYS returns single */
int  i;
int  firsttype,original_firsttype,localtype,coercedtype;
BOOL coercion;
CODE *cx[5];

 firsttype=ptr_term();
 localtype=firsttype;
 
 while (sym == raiseto)
 {
  if ((firsttype == shorttype) || (firsttype == longtype))
  {
   /* may need to coerce to singletype */
   gen_coerce_slots(cx, 5);
  }

  insymbol();
  factype=ptr_term();
  if (factype == undefined) return(factype);
  original_firsttype=firsttype; /* in case of SHORT->single coerce later */
  coercion=coerce(&firsttype,&factype,cx);
    
  if (coercion)
  {
   coercedtype=factype;

   /* already singletype? */
   if (coercedtype != singletype)
   {
    /* neither operands are singletype */ 
    change_Flt(original_firsttype,cx); /* handles SHORT->single coerce */
    gen_Flt(factype);
   }

   gen_rt_call("_power");	/* - Call exponentiation function. */
   gen_stack_cleanup(8);	/* - Remove parameters from stack. */
   gen("move.l","d0","-(sp)");  /* - Push the result. */

   enter_XREF("_MathTransBase"); /* opens IEEE SP transcendental libraries */

   localtype=singletype;  /* MUST always return a single-precision value
			     because exponent might be -ve! */ 
  } 
  else _error(4); /* type mismatch */

  firsttype=localtype;  /* moving record of last sub-expression type */
 }
 return(localtype);
}

int negterm()
{
int  localtype;
BOOL negate=FALSE;

 /* unary negation? */
 if (sym == minus) negate=TRUE;
 if ((sym == minus) || (sym == plus)) insymbol();
 
 localtype=expterm();
 if (localtype == undefined) return(localtype);

 if (negate)
 {
  switch(localtype)
  {
   case shorttype  : gen("neg.w","(sp)","  "); break;

   case longtype   : gen("neg.l","(sp)","  "); break;

   case singletype : gen("move.l","(sp)+","d0");
       gen_float_call("_LVOIEEESPNeg");
       gen("move.l","d0","-(sp)");
       break;
   case stringtype : _error(4); break;
  }
 }
 return(localtype);
}

int prodterm()
{
/*
   multiplication     	    -> returns long or single
   floating-point division  -> returns single
*/
int  op,i;
int  firsttype,original_firsttype,localtype,coercedtype;
BOOL coercion;
CODE *cx[5];

 firsttype=negterm();
 localtype=firsttype;
 
 while ((sym == multiply) || (sym == fdiv))
 {
  if ((firsttype == shorttype) || (firsttype == longtype))
  {
   /* may need to coerce to singletype or longtype */
   gen_coerce_slots(cx, 5);
  }

  op=sym;  /* multiply or fdiv ? */

  insymbol();
  negtype=negterm();

  if (negtype == undefined) return(negtype);

  /* save firsttype in case of a SHORT->single coercion 
     later because coercion will need to start over again 
     to avoid short->single code overwriting short->long code */

  original_firsttype=firsttype; 
  coercion=coerce(&firsttype,&negtype,cx);
    
  /* if not stringtype, perform operation */
  if (coercion) 
  {
   coercedtype=negtype;

   /* make sure operands are singletype if float division */
   if ((op == fdiv) && (coercedtype != singletype))
   {
    /* neither operands are singletype 
       -> both short or long */ 
    change_Flt(original_firsttype,cx); /* handles SHORT->single correctly */
    gen_Flt(negtype);
    coercedtype=singletype;
   }

   if ((op == multiply) && (coercedtype != longtype)) 
      pop_operands(coercedtype);

   switch(op)
   {
    case multiply : switch(coercedtype)
		    {
		     case shorttype  :  gen("muls","d1","d0");
					localtype=longtype;
					break;
			
		     case longtype   :	/* args on stack */
					if (cpu020_opt)
					{
					    gen("move.l","(sp)+","d1");
					    gen("move.l","(sp)+","d0");
					    gen("muls.l","d1","d0");
					}
					else
					{
					    gen_rt_call("lmul");
					    gen_stack_cleanup(8);
					}
					localtype=longtype;
					break;

		     case singletype :  gen_float_call("_LVOIEEESPMul");
					localtype=singletype;
      		     			break;
		    }
		    break;

    case fdiv     : gen("move.l","(sp)+","d1");  /* 2nd operand */
		    gen("move.l","(sp)+","d0");  /* 1st operand */
		    gen_float_call("_LVOIEEESPDiv");
		    localtype=singletype;
      		    break;
   }

   push_result(localtype);  /* result */

  } 
  else _error(4); /* notype -> type mismatch */

  firsttype=localtype;  /* moving record of last sub-expression type */
 }
 return(localtype);
}

int idivterm()
{
/* integer division -- LONG = LONG \ LONG */
int  i;
int  firsttype,localtype;
int  targettype=longtype;
CODE *cx[5];

 firsttype=prodterm();
 localtype=firsttype;

 while (sym == idiv) 
 {
  firsttype=make_integer(firsttype);  /* short or long -> 1st approximation */ 

  /* may need to coerce to long */
  gen_coerce_slots(cx, 3);

  if (firsttype == undefined) return(firsttype);

  coerce(&firsttype,&targettype,cx);  /* make sure it's a long dividend */
  localtype=firsttype;

  insymbol();
  prodtype=prodterm();
  if (prodtype == undefined) return(prodtype); 
  prodtype=make_integer(prodtype);  /* short or long at first */

  if ((firsttype != notype) && (prodtype != notype) &&
      (firsttype != stringtype) && (prodtype != stringtype))
  {
   if (prodtype == shorttype) make_long();  /* ensure that divisor is LONG! */
   prodtype=longtype;
   localtype=prodtype;

   /* integer division - args on stack */
   if (cpu020_opt)
   {
       gen("move.l","(sp)+","d1");
       gen("move.l","(sp)+","d0");
       gen("divs.l","d1","d0");
       gen("move.l","d0","-(sp)");
   }
   else
   {
       gen_rt_call("ace_ldiv");
       gen_stack_cleanup(8);
       gen("move.l","d0","-(sp)");
   }
  }
  else _error(4); /* notype -> type mismatch */
  firsttype=localtype;  /* moving record of last sub-expression type */
 }
 return(localtype);
}

int modterm()
{
/* modulo arithmetic -> returns remainder of long integer or float division */
int  i;
int  firsttype,localtype;
int  targettype=longtype;
CODE *cx[5];

 firsttype=idivterm();
 localtype=firsttype;

 while (sym == modsym) 
 {
  /* may need to coerce to single */
  gen_coerce_slots(cx, 5);

  if (firsttype == undefined) return(firsttype);

  insymbol();
  idivtype=idivterm();

  if (idivtype == undefined) return(idivtype);

  /* perform integer or float modulo operation */
  if ((firsttype != notype) && (idivtype != notype) &&
      (firsttype != stringtype) && (idivtype != stringtype))
  {
   /* dividend (firsttype) is either short, long or single */

   if ((firsttype == singletype) || (idivtype == singletype))
   {
    /* single MOD */
    coerce(&firsttype,&idivtype,cx);
    /***************/
   }
   else 
   {
    /* integer MOD */
    if (idivtype == shorttype)
    {
     make_long();  /* ensure that divisor is LONG! */
     idivtype=longtype;
    }
    
    if (firsttype == shorttype)
       coerce(&firsttype,&targettype,cx);
    /***************/
   }

   localtype=idivtype;  /* short or single */

   if (localtype == longtype)
   {
    /* integer MOD - args on stack */
    if (cpu020_opt)
    {
        gen("move.l","(sp)+","d1");
        gen("move.l","(sp)+","d0");
        gen("divsl.l","d1","d1:d0");
        gen("move.l","d1","-(sp)");
    }
    else
    {
        gen_rt_call("ace_lrem");
        gen_stack_cleanup(8);
        gen("move.l","d0","-(sp)");
    }
   }
   else
   {
    /* single MOD */
    gen("move.l","(sp)+","d1");   /* divisor */
    gen("move.l","(sp)+","d0");   /* dividend */
    gen_rt_call("_modfloat");
    gen("move.l","d0","-(sp)");
    enter_XREF("_MathBase");
    localtype=singletype;
   }
  }
  else _error(4); /* notype -> type mismatch */
  firsttype=localtype;  /* moving record of last sub-expression type */
 }
 return(localtype);
}

int simple_expr()
{
int  op,i;
int  firsttype,localtype;
BOOL coercion;
CODE *cx[5];
char buf[20];

 firsttype=modterm();
 localtype=firsttype;

 while ((sym == plus) || (sym == minus))
 {
  if ((firsttype == shorttype) || (firsttype == longtype))
  {
   /* may need to coerce */
   gen_coerce_slots(cx, 5);
  }
  op=sym;
  insymbol();
  modtype=modterm();
  if (modtype == undefined) return(modtype);
  coercion=coerce(&firsttype,&modtype,cx);
  localtype=modtype;
  if (coercion)
  {
   switch(op)
   {
    case plus :  if ((modtype != stringtype) && (modtype != shorttype))
   {
      gen("move.l","(sp)+","d1");
    gen("move.l","(sp)+","d0");
   }

   switch(modtype)
   {
    case shorttype  : 	gen_pop(shorttype, "d1");
          		gen_pop(shorttype, "d0");
            		gen("add.w","d1","d0");
                	break;
 
    case longtype   :	gen("add.l","d1","d0");
    		    	break;

    case singletype : 	gen_float_call("_LVOIEEESPAdd");
        		break;

    case stringtype : 	/* copy source to temp string (bounded) */
        		gen("move.l","(sp)+","a2"); /* 2nd */
        		gen("move.l","(sp)+","a1"); /* 1st */
			make_temp_string();
        		gen("lea",tempstrname,"a0");
			sprintf(buf,"#%d",MAXSTRLEN);
			gen("move.l",buf,"d1");
        		gen_rt_call("_strncpy");
        		/* append 2nd string (bounded) */
        		gen("lea",tempstrname,"a0");
        		gen("move.l","a2","a1");
			gen("move.l",buf,"d1");
        		gen_rt_call("_strncat");
        		gen("pea",tempstrname,"  ");
        		break;
   }
  
   if (modtype != stringtype)
      gen_push(modtype, "d0");
                 break;

    case minus : if ((modtype != stringtype) && (modtype != shorttype))
   {
    gen("move.l","(sp)+","d1");
    gen("move.l","(sp)+","d0");
   }

   switch(modtype)
   {
    case shorttype  : 	gen_pop(shorttype, "d1");
   		     	gen_pop(shorttype, "d0");
        		gen("sub.w","d1","d0");
                	break;
 
    case longtype   : 	gen("sub.l","d1","d0");
         		break;

    case singletype :	gen_float_call("_LVOIEEESPSub");
        		break;

    case stringtype : 	_error(4); break;
  }
  
   	if (modtype != stringtype)
      		gen_push(modtype, "d0");
     }
    } 
    else _error(4); /* notype -> type mismatch */
   firsttype=localtype;  /* moving record of last sub-expression type */
  }
 return(localtype);
}

BOOL relop(op)
int op;
{
 if ((op == equal) || (op == notequal) || (op == gtrthan) || 
     (op == lessthan) || (op == gtorequal) || (op == ltorequal))
     return(TRUE);
 else
     return(FALSE);
}

char *cond_branch_op(op)
int op;
{
 switch(op)
 {
  case equal     : return("beq.s");
  case notequal  : return("bne.s");
  case lessthan  : return("blt.s");
  case gtrthan   : return("bgt.s");
  case ltorequal : return("ble.s");
  case gtorequal : return("bge.s");
 }
}

void make_label(name,lab)
char *name;
char *lab;
{
char num[40];
 
 strcpy(name,"_lab");
 itoa(labelcount++,num,10);
 strcat(name,num);
 strcpy(lab,name);
 strcat(lab,":\0");
} 

int relexpr()
{
/* relational expression -> pass through this only ONCE */
int  i,op=undefined;
int  firsttype,localtype;
char labname[80],lablabel[80],branch[6];
BOOL coercion;
CODE *cx[5];

 firsttype=simple_expr();
 localtype=firsttype;

 if (relop(sym))
 {
  if ((firsttype == shorttype) || (firsttype == longtype))
  {
   /* may need to coerce */
   gen_coerce_slots(cx, 5);
  }
  op=sym;
  insymbol();
  simptype=simple_expr();
  if (simptype == undefined) return(simptype);
  coercion=coerce(&firsttype,&simptype,cx);
  localtype=simptype;
  if (coercion)
  {
   
   /* compare on basis of type -> d5 = d0 op d1 */
   switch(simptype)
   {
    case shorttype  : 	gen_pop(shorttype, "d1");  /* 2nd */
        		gen_pop(shorttype, "d0");  /* 1st */
        		gen("moveq","#-1","d5");     /* assume true */
        		gen("cmp.w","d1","d0");
        		break;

    case longtype   : 	gen_pop(longtype, "d1");  /* 2nd */
        		gen_pop(longtype, "d0");  /* 1st */
        		gen("moveq","#-1","d5");     /* assume true */
        		gen("cmp.l","d1","d0");
        		break;

    case singletype : 	gen_pop(singletype, "d1");  /* 2nd */
        		gen_pop(singletype, "d0");  /* 1st */
        		gen("moveq","#-1","d5");     /* assume true */
        		gen_float_call("_LVOIEEESPCmp");
        		break;

    case stringtype : 	gen("move.l","(sp)+","a1");  /* addr of 2nd string */
			gen("move.l","(sp)+","a0");  /* addr of 1st string */
			switch(op)
			{
			 case equal     : gen_rt_call("_streq");
					  break;
			 case notequal  : gen_rt_call("_strne");
					  break;
			 case lessthan  : gen_rt_call("_strlt");
					  break;
			 case gtrthan   : gen_rt_call("_strgt");
					  break;
			 case ltorequal : gen_rt_call("_strle");
					  break;
			 case gtorequal : gen_rt_call("_strge");
					  break;
			}
			gen("move.l","d0","-(sp)"); /* push boolean result */
			break;

    case atomtype   :	if (op != equal && op != notequal) _error(4);
			gen_pop(longtype, "d1");
			gen_pop(longtype, "d0");
			gen("moveq","#-1","d5");
			gen("cmp.l","d1","d0");
			break;
    }

    /* leave result on stack according to operator (-1 = true, 0 = false) */
    /* (this code for short,long & single comparisons only) */
    if (simptype != stringtype)
    {	
     make_label(labname,lablabel);
     strcpy(branch,cond_branch_op(op));
     gen(branch,labname,"  ");
     gen("moveq","#0","d5"); /* not true */
     gen(lablabel,"  ","  ");
     gen("move.l","d5","-(sp)"); /* boolean result on stack */
    }
   } else _error(4);
  }

 if (op == undefined) 
    return(localtype);
 else
    return(longtype);  /* BOOLEAN! */  
}

int notexpr()
{
int localtype,op;

 op=sym;
 if (sym == notsym) insymbol();

 localtype=relexpr();

 if (op == notsym)
 {
  localtype=make_integer(localtype);
  if (localtype == notype) return(localtype);
  if (localtype == shorttype)
   gen("not.w","(sp)","  ");
  else
   gen("not.l","(sp)","  ");
 }
 return(localtype);
}
  
int andexpr()
{
int  op,i;
int  firsttype,localtype;
CODE *cx[5];
 
 firsttype=notexpr();
 localtype=firsttype;

 if (sym == andsym)
 {
  firsttype=make_integer(firsttype);  
  if (firsttype != notype)
  {
   while (sym == andsym)
   {
    if ((firsttype == shorttype) || (firsttype == longtype))
    {
     /* may need to coerce */
     gen_coerce_slots(cx, 5);
    }
    op=sym;
    insymbol();
    nottype=notexpr(); 
    if (nottype == undefined) return(nottype);
    nottype=make_integer(nottype);
    coerce(&firsttype,&nottype,cx);
    localtype=nottype;
    if (nottype != notype)
    {
     pop_operands(nottype);
     if (nottype == shorttype) 
     gen("and.w","d1","d0");
     else
     gen("and.l","d1","d0");
     push_result(nottype);
    } else _error(4);
   }
  } else _error(4);
  firsttype=localtype;
 }
 return(localtype);
}

int orexpr()
{
int  op,i;
int  firsttype,localtype;
CODE *cx[5];
 
 firsttype=andexpr();
 localtype=firsttype;

 if ((sym == orsym) || (sym == xorsym))
 {
  firsttype=make_integer(firsttype);  
  if (firsttype != notype)
  {
   while ((sym == orsym) || (sym == xorsym))
   {
   if ((firsttype == shorttype) || (firsttype == longtype))
    {
     /* may need to coerce */
     gen_coerce_slots(cx, 5);
    }
    op=sym;
    insymbol();
    andtype=andexpr();
    if (andtype == undefined) return(andtype); 
    andtype=make_integer(andtype);
    coerce(&firsttype,&andtype,cx);
    localtype=andtype;
    if (andtype != notype)
    {
     pop_operands(andtype);  
     switch(op)
     {
      case orsym  : if (andtype == shorttype)
   			gen("or.w","d1","d0");
            	    else
   			gen("or.l","d1","d0");
               	    break;

      case xorsym : if (andtype == shorttype)
          		gen("eor.w","d1","d0");
      		    else
                        gen("eor.l","d1","d0");
      		    break;
     }
     push_result(andtype);
    } else _error(4);
   }
  } else _error(4);
  firsttype=localtype;
 }
 return(localtype);
}

int eqvexpr()
{
int  op,i;
int  firsttype,localtype;
CODE *cx[5];
 
 firsttype=orexpr();
 localtype=firsttype;

 if (sym == eqvsym)
 {
  firsttype=make_integer(firsttype);  
  if (firsttype != notype)
  {
   while (sym == eqvsym)
   {
   if ((firsttype == shorttype) || (firsttype == longtype))
    {
     /* may need to coerce */
     gen_coerce_slots(cx, 5);
    }
    op=sym;
    insymbol();
    ortype=orexpr(); 
    if (ortype == undefined) return(ortype);
    ortype=make_integer(ortype);
    coerce(&firsttype,&ortype,cx);
    localtype=ortype;
    if (ortype != notype)
    {
     pop_operands(ortype);
     if (ortype == shorttype) 
     {
         gen_rt_call("_eqvw");
     }
     else 
       {
         gen_rt_call("_eqvl");
       }
      push_result(ortype);
    } else _error(4);
   }
  } else _error(4);
  firsttype=localtype;
 }
 return(localtype);
}

int expr()
{
int  op,i;
int  firsttype,localtype;
CODE *cx[5];
 
 firsttype=eqvexpr();
 localtype=firsttype;

 if (sym == impsym)
 {
  firsttype=make_integer(firsttype);  
  if (firsttype != notype)
  {
   while (sym == impsym)
   {
   if ((firsttype == shorttype) || (firsttype == longtype))
   {
     /* may need to coerce */
     gen_coerce_slots(cx, 5);
    }
    op=sym;
    insymbol();
    eqvtype=eqvexpr(); 
    if (eqvtype == undefined) return(eqvtype);
    eqvtype=make_integer(eqvtype);
    coerce(&firsttype,&eqvtype,cx);
    localtype=eqvtype;
    if (eqvtype != notype)
    {
     pop_operands(eqvtype);
     if (eqvtype == shorttype) 
     {
         gen_rt_call("_impw");
     }
     else 
       {
         gen_rt_call("_impl");
       }
     push_result(eqvtype);
    } else _error(4);
   }
  } else _error(4);
  firsttype=localtype;
 }
 return(localtype);
}

void pop_operands(typ)
int typ;
{
     gen_pop(typ, "d0");  /* 2nd operand */
     gen_pop(typ, "d1");  /* 1st operand -> d0 = d1 op d0 */
}

void push_result(typ)
int typ;
{
 gen_push(typ, "d0");
}

void gen_round(type)
int type;
{  
/*
** Convert float to integer
** with rounding.
*/
  gen("move.l","(sp)+","d0");
  gen_rt_call("_round");
  gen("move.l","d0","-(sp)");
  enter_XREF("_MathBase");

  /*
  ** Only relevant when called from
  ** assign_coerce() and STOREType=shorttype.
  */
  if (type == shorttype)
  {
   gen("move.l","(sp)+","d0");
   gen("move.w","d0","-(sp)");
  }
}  
 
void gen_Flt(typ)
int typ;
{
/* convert an integer to a single-precision float */
  if (typ == singletype) return;  /* already a float! */

  if (typ == stringtype) _error(4); /* can't do it */

  gen_pop(typ, "d0");

  if (typ == shorttype) gen_ext_to_long(FALSE, "d0"); /* extend sign */

  gen_float_call("_LVOIEEESPFlt");
  gen("move.l","d0","-(sp)");
}

void change_Flt(exptyp,cx)
int  exptyp;
CODE *cx[];
{
/* convert an integer to a float */
  if (exptyp == shorttype)
     change(cx[0],"move.w","(sp)+","d0");
  else
     change(cx[0],"move.l","(sp)+","d0");
  if (exptyp == shorttype) change(cx[1],"ext.l","d0","  ");
  change(cx[2],"move.l","_MathBase","a6");
  change(cx[3],"jsr","_LVOIEEESPFlt(a6)","  ");
  change(cx[4],"move.l","d0","-(sp)");
  enter_XREF("_LVOIEEESPFlt");
  enter_XREF("_MathBase");
}

int make_integer(oldtyp)
int oldtyp;
{
 if (oldtyp == stringtype) return(notype); /* can't do it! */
 else
 if (oldtyp == atomtype) return(oldtyp); /* pass through */
 else
 if (oldtyp == singletype)
 {
  gen_round(oldtyp);
  return(longtype);
 }
 else
 return(oldtyp);  /* already an integer */
}

void make_sure_short(type)
int type;
{
 if (type == longtype) make_short();
 else
 if (type == singletype) { make_integer(type); make_short(); }
 else
 if (type == stringtype) _error(4);
}

void make_sure_long(type)
int type;
{
 if (type == shorttype) make_long();
 else
 if (type == singletype) make_integer(type);
 else
 if (type == stringtype) _error(4);
}
