/* << ACE >>

   -- Amiga BASIC Compiler --

   ** Parser: variable assignment code **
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
	   6th,22nd December 1992,
	   6th January 1993,
	   12th,15th February 1993,
	   12th,16th April 1993,
	   20th,30th June 1993,
	   11th October 1993,
	   5th,16th-18th December 1993,
	   2nd January 1994,
	   21st June 1994,
	   20th August 1994,
	   1st,10th September 1994,
	   1st October 1994,
	   11th March 1995
*/

#include "acedef.h"

#define QUN_CODE 3

/* externals */
extern	int	sym;
extern	int	lastsym;
extern	int	obj;
extern	int	typ;
extern	char   	id[MAXIDSIZE]; 
extern	char   	ut_id[MAXIDSIZE];
extern	SHORT  	shortval;
extern	LONG   	longval; 
extern	float   singleval;
extern	char   	stringval[MAXSTRLEN];
extern	SYM	*curr_item;
extern	SHORT	dimsize[MAXDIMS];
extern	char   	string_const_start[7];
extern	char   	string_const_end[4];
extern	int  	lev;
extern	int  	strstorecount;
extern	int	stringvarcount;
extern	char 	strstorename[80],strstorelabel[80];
extern	int	storetype;
extern	int  	arraycount;
extern	char 	tempstrname[80];
extern	BOOL 	readpresent;
extern	BOOL 	have_lparen;
extern	BOOL 	have_equal;
extern	SYM	*last_addr_sub_sym;
extern	int	last_bind_bound_count;
extern	BOOL	module_opt;
extern	SYM	*tab_head[];

/* functions */

/* Search level-ZERO symbol table for a method SYM whose name starts
   with _METH_<id>_ and has object == subprogram.  This allows
   "Draw = value" inside a METHOD body to find _METH_DRAW_SHAPE. */
static SYM *find_method_return_sym(name)
char *name;
{
 char prefix[MAXIDSIZE+8];
 int plen;
 SYM *p;

 strcpy(prefix, "_METH_");
 strcat(prefix, name);
 strcat(prefix, "_");
 plen = strlen(prefix);

 p = tab_head[ZERO]->next;
 while (p != NULL)
 {
  if (p->object == subprogram && strncmp(p->name, prefix, plen) == 0)
     return p;
  p = p->next;
 }
 return NULL;
}

char* itoa(int value, char *str, int base) {
    sprintf(str, "%d", value);
    return str;
}

char* ltoa(long int value, char *str, int base) {
    sprintf(str, "%ld", value);
    return str;
}

char* strupr(char *str) {
    char *ptr = str;
    
    while (*ptr != '\0') {
        if (*ptr >= 'a' && *ptr <= 'z') {
            *ptr = *ptr - 32;
        }
        ptr++;
    }
    return str;
}

unsigned long fsize(char *file) {
    unsigned long len;
    FILE *f = fopen(file, "r");
    fseek(f, 0, SEEK_END);
    len = (unsigned long)ftell(f);
    fclose(f);
    return len;
}

int assign_coerce(int storetype, int exptype)
{
 /* coerce expression type to store type */

 if (((storetype == stringtype) && (exptype != stringtype)) ||
    ((storetype != stringtype) && (exptype == stringtype))) return(notype);
 else
 if (((storetype == atomtype) && (exptype != atomtype)) ||
    ((storetype != atomtype) && (exptype == atomtype))) return(notype);
 else
 if (((storetype == shorttype) || (storetype == longtype))
    && (exptype == singletype)) 
 {
  gen_round(storetype);
 } 
 else
 if ((storetype == singletype) &&
     ((exptype == shorttype) || (exptype == longtype))) 
 {
  gen_Flt(exptype);
 }
 else
 if ((storetype == longtype) && (exptype == shorttype))
 {
  gen("move.w","(sp)+","d0");
  gen_ext_to_long(FALSE, "d0");
  gen("move.l","d0","-(sp)");
 }
 else
 if ((storetype == shorttype) && (exptype == longtype))
 {
  gen("move.l","(sp)+","d0");
  /*gen("andi.l","#$ffff","d0");*/
  gen("move.w","d0","-(sp)");
 }

 return(storetype);  /* could be bytetype (for struct member) */
}

void make_string_store(void)
{
char numbuf[40];

 itoa(strstorecount++,numbuf,10);
 strcpy(strstorename,"_stringstore");
 strcat(strstorename,numbuf);
 strcpy(strstorelabel,strstorename);
 strcat(strstorelabel,":\0");
}

void create_string_variable(SYM *string_item, int string_size)
{
/* creates a unique BSS object for a string variable 
   and stores its address in the string variable
   pointer in the stack frame. 
*/
char stringvarname[40],stringvarlabel[40],bss_size[20];
char numbuf[10],addrbuf[20];

 /* keep a record of "stringvar" number which is
    about to be created (for simple string variables
    and string SUBs only) for future reference. 
 */
 string_item->numconst.longnum = stringvarcount;

 /* make name of BSS object */
 strcpy(stringvarname,"_stringvar");
 itoa(stringvarcount++,numbuf,10);
 /* name */
 strcat(stringvarname,numbuf);
 /* label */
 strcpy(stringvarlabel,stringvarname);
 strcat(stringvarlabel,":\0");
 
 /* size of BSS object */
 itoa(string_size,numbuf,10);
 strcpy(bss_size,"ds.b ");
 strcat(bss_size,numbuf);

 /* enter bss object */
 enter_BSS(stringvarlabel,bss_size);

 /* store bss object address in stack frame */
 gen_frame_addr(string_item->address, addrbuf);

 gen("pea",stringvarname,"  ");
 gen("move.l","(sp)+",addrbuf); 
}

void assign_to_string_variable(SYM *string_item, int string_size)
{
/* assigns a string on the stack 
   to the specified string variable 
*/
char addrbuf[20],buf[80];

 /* get stack frame address holder */
 gen_frame_addr(string_item->address, addrbuf);

 if (string_item->new_string_var)
 {
  /* create a BSS object for new string variable */
  create_string_variable(string_item,string_size);
  string_item->new_string_var=FALSE;  
 }
 else
 if (string_item->decl != declared && !string_item->shared)
 {
  /* Make sure there is a valid address in the 
     variable's stack-frame address holder EACH
     time the variable is to be assigned a value.

     The reason is that unlike a declared string
     variable or array, an undeclared string variable 
     might not have a valid address at the time of 
     assignment since the first occurrence of said 
     variable may be as part of a case statement which 
     might NEVER be reached.

     However, we still need string variable address
     in stack frame for other purposes (eg: passing
     to SUBs, use in factor() etc). 
   */
   sprintf(buf,"#_stringvar%ld",string_item->numconst.longnum);
   gen("move.l",buf,addrbuf);
 }

 /* copy string on stack to variable (bounded) */
 gen("move.l","(sp)+","a1");  /* source */
 gen("move.l",addrbuf,"a0");  /* destination */
 sprintf(buf,"#%ld",(long)string_item->size);
 gen("move.l",buf,"d1");
 gen_rt_call("_strncpy");     /* bounded copy */
}

void assign_to_string_array(addrbuf, element_size)
char *addrbuf;
LONG element_size;
{
/* - assigns a string on the stack
     to the specified string array element.
   - assumes absolute index is in d7.
*/
char buf[20];

 gen("move.l","(sp)+","a1"); /* source */
 gen("move.l",addrbuf,"a0");
 gen("adda.l","d7","a0");    /* destination */

 sprintf(buf,"#%ld",(long)element_size);
 gen("move.l",buf,"d1");
 gen_rt_call("_strncpy");    /* bounded copy */
}

void assign_to_struct(SYM *item)
{
/* assign either an address to
   a structure variable or a
   value to one of its members.
*/
SYM    *structype;
char   addrbuf[40],absbuf[40],numbuf[40];
STRUCM *member;
int    exprtype,storetype;
ULONG  total_offset;
ULONG  deref_offsets[16];
int    num_derefs,i;

 if (sym == memberpointer)
 {
  /* assign value to a member */

  /* get pointer to structure
     type definition.
  */
  structype = item->other;

  insymbol();

  if (sym != ident)
     _error(7);
  else
  {
   /* does member exist? */
   member = structmem_exist(structype,id);

   if (member == NULL)
      { _error(67); insymbol(); }  /* not a member! */
   else
   {
    /* resolve chained -> for embedded struct and struct pointer members,
       recording dereference points for struct pointers */
    total_offset = member->offset;
    num_derefs = 0;

    insymbol();
    while (sym == memberpointer
           && (member->type == structure || member->type == structptrtype))
    {
     if (member->type == structptrtype)
     {
      /* record dereference point */
      if (num_derefs < 16)
         deref_offsets[num_derefs++] = total_offset;
      total_offset = 0;
     }

     insymbol();
     if (sym != ident)
        { _error(7); member = NULL; break; }

     member = structmem_exist(member->structdef,id);
     if (member == NULL)
        { _error(67); break; }

     total_offset += member->offset;
     insymbol();
    }

    /* struct array indexing in assignment? */
    if (member != NULL && member->type == structure && sym == lparen
        && member->structdef != NULL
        && member->strsize > member->structdef->size)
    {
     int idx_type;
     ULONG elem_size = member->structdef->size;
     ULONG post_offset;

     /* load struct base address */
     gen_frame_addr(item->address, addrbuf);
     if (item->shared && lev == ONE)
     {
      gen("movea.l",addrbuf,"a0");
      gen("movea.l","(a0)","a0");
     }
     else
         gen("movea.l",addrbuf,"a0");

     /* apply pre-array struct pointer dereferences */
     for (i = 0; i < num_derefs; i++)
     {
      ltoa(deref_offsets[i],absbuf,10);
      strcat(absbuf,"(a0)");
      gen("movea.l",absbuf,"a0");
     }

     /* offset to array base */
     sprintf(numbuf,"#%ld",(long)total_offset);
     gen("adda.l",numbuf,"a0");

     /* save a0 (will be clobbered by expr) */
     gen("move.l","a0","-(sp)");

     /* evaluate index expression */
     insymbol();  /* skip ( */
     idx_type = expr();
     if (sym != rparen) _error(9);

     /* pop index into d0 */
     if (idx_type == shorttype)
        gen("move.w","(sp)+","d0");
     else
        gen("move.l","(sp)+","d0");

     /* multiply by element size */
     sprintf(numbuf,"#%ld",(long)elem_size);
     gen("mulu",numbuf,"d0");

     /* restore a0 and add indexed offset */
     gen("movea.l","(sp)+","a0");
     gen("adda.l","d0","a0");

     /* resolve further -> chaining into the indexed element */
     post_offset = 0;
     insymbol();  /* past ) */
     while (sym == memberpointer)
     {
      insymbol();
      if (sym != ident)
         { _error(7); return; }

      member = structmem_exist(member->structdef,id);
      if (member == NULL)
         { _error(67); return; }

      if (member->type == structptrtype)
      {
       sprintf(numbuf,"#%ld",(long)post_offset);
       gen("adda.l",numbuf,"a0");
       gen("movea.l","(a0)","a0");
       post_offset = 0;
      }

      post_offset += member->offset;
      insymbol();
     }

     /* typed array indexing after struct array? */
     if (member != NULL && member->strsize > 0
         && member->type != stringtype && member->type != structure
         && sym == lparen)
     {
      gen_typed_array_addr(post_offset, member->type);
      gen("move.l","a0","-(sp)");
      if (sym != equal)
         { _error(5); return; }
      insymbol();
      exprtype = expr();
      if (member->type == bytetype) storetype = shorttype;
      else storetype = member->type;
      storetype = assign_coerce(storetype,exprtype);
      if (storetype == notype)
         _error(4);
      else
         gen_store_value_a0(member->type);
      return;
     }

     /* expect = */
     if (sym != equal)
        { _error(5); return; }

     /* check for invalid assignment to array member */
     if (member->strsize > 0 && member->type != stringtype
         && member->type != structure)
        { _error(4); return; }

     /* push target address onto stack */
     sprintf(numbuf,"#%ld",(long)post_offset);
     gen("adda.l",numbuf,"a0");
     gen("move.l","a0","-(sp)");

     /* evaluate RHS expression */
     insymbol();
     exprtype = expr();

     /* coerce types */
     if (member->type == bytetype)
        storetype = shorttype;
     else
     if (member->type == structptrtype)
        storetype = longtype;
     else
        storetype = member->type;

     storetype = assign_coerce(storetype,exprtype);
     if (storetype == notype)
        _error(4);
     else
     {
      /* pop RHS value, pop target address, store */
      if (member->type == bytetype)
      {
       gen("move.w","(sp)+","d0");
       gen("movea.l","(sp)+","a0");
       gen("move.b","d0","(a0)");
      }
      else
      if (member->type == stringtype)
      {
       gen("move.l","(sp)+","a1");
       gen("movea.l","(sp)+","a0");
       sprintf(numbuf,"#%ld",(long)member->strsize);
       gen("move.l",numbuf,"d1");
       gen_rt_call("_strncpy");
      }
      else
      if (member->type == shorttype)
      {
       gen("move.w","(sp)+","d0");
       gen("movea.l","(sp)+","a0");
       gen("move.w","d0","(a0)");
      }
      else
      {
       gen("move.l","(sp)+","d0");
       gen("movea.l","(sp)+","a0");
       gen("move.l","d0","(a0)");
      }
     }
     return;
    }

    if (member == NULL)
       ;  /* error already reported */
    else
    if (member->strsize > 0 && member->type != stringtype
        && member->type != structure && sym == lparen)
    {
     /* indexed typed array assignment */
     gen_frame_addr(item->address, addrbuf);
     if (item->shared && lev == ONE)
     {
      gen("movea.l",addrbuf,"a0");
      gen("movea.l","(a0)","a0");
     }
     else
         gen("movea.l",addrbuf,"a0");
     for (i = 0; i < num_derefs; i++)
     {
      ltoa(deref_offsets[i],absbuf,10);
      strcat(absbuf,"(a0)");
      gen("movea.l",absbuf,"a0");
     }
     gen_typed_array_addr(total_offset, member->type);
     gen("move.l","a0","-(sp)");
     if (sym != equal)
        { _error(5); return; }
     insymbol();
     exprtype = expr();
     if (member->type == bytetype) storetype = shorttype;
     else storetype = member->type;
     storetype = assign_coerce(storetype,exprtype);
     if (storetype == notype)
        _error(4);
     else
        gen_store_value_a0(member->type);
    }
    else
    if (sym != equal)
       _error(5);
    else
    if (member->strsize > 0 && member->type != stringtype
        && member->type != structure)
       _error(4);  /* can't assign to array member */
    else
    {
     insymbol();
     exprtype=expr();

     /* treat byte type as a SHORT when coercing,
        treat struct pointer as LONG */
     if (member->type == bytetype)
        storetype=shorttype;
     else
     if (member->type == structptrtype)
        storetype=longtype;
     else
        storetype=member->type;  /* short, long, single */

     storetype = assign_coerce(storetype,exprtype);
     if (storetype == notype)
         _error(4);   /* type mismatch */
     else
     {
      /* address of structure */
      gen_frame_addr(item->address, addrbuf);

      if (item->shared && lev == ONE)
      {
	 gen("movea.l",addrbuf,"a0");  /* structure variable address */
	 gen("movea.l","(a0)","a0");   /* start address of structure */
      }
      else
          gen("movea.l",addrbuf,"a0"); /* start address of structure */

      /* apply struct pointer dereferences */
      for (i = 0; i < num_derefs; i++)
      {
       ltoa(deref_offsets[i],absbuf,10);
       strcat(absbuf,"(a0)");
       gen("movea.l",absbuf,"a0");
      }

      /* offset from struct start (using accumulated total_offset) */
      if (member->type != stringtype)
      {
       ltoa(total_offset,absbuf,10);
       strcat(absbuf,"(a0)");
      }

      if (member->type == bytetype)
      {
       gen("move.w","(sp)+","d0");
       gen("move.b","d0",absbuf);  /* byte */
      }
      else
      if (member->type == stringtype)  /* string */
      {
       sprintf(numbuf,"#%ld",(long)total_offset);
       gen("move.l","(sp)+","a1");  /* source */
       gen("adda.l",numbuf,"a0");   /* destination = struct address + offset */
       sprintf(numbuf,"#%ld",(long)member->strsize);
       gen("move.l",numbuf,"d1");
       gen_rt_call("_strncpy");     /* bounded copy */
      }
      else
      if (member->type == shorttype)
         gen("move.w","(sp)+",absbuf);  /* short */
      else
         gen("move.l","(sp)+",absbuf);  /* long, single */
     }
    }
   }
  }
 }
 else
 {
  /* assign address of structure */
  if (sym != equal)
     _error(5); 
  else
  {
   insymbol();
   if (expr() != longtype)
      _error(4);
   else
   { 
    /* address of structure */
    gen_frame_addr(item->address, addrbuf);
    
    if (item->shared && lev == ONE)
    {     
       gen("movea.l",addrbuf,"a0");     /* address of structure variable */
       gen("move.l","(sp)+","(a0)");    /* store new address in variable */
    }
    else
        gen("move.l","(sp)+",addrbuf);  /* store new address in variable */
   }
  }
 }
}

void assign(void)
{
char addrbuf[80],numbuf[80],sub_name[80];
char ext_name[MAXIDSIZE],buf[MAXIDSIZE];
SYM  *storage_item;
int  oldlevel;
int  exprtype;

 /* in case it's a subprogram */
 strcpy(sub_name,"_SUB_");
 strcat(sub_name,id);

 make_ext_name(ext_name,ut_id);

 /* does it exist? */
 if (exist(id,constant)) { _error(53); return; }
 else
 if (exist(id,array)) obj=array;
 else
 if (exist(id,structure) || exist(id,classobj)) { assign_to_struct(curr_item); return; }
 else
 if (exist(sub_name,subprogram)) obj=subprogram;
 else
 if ((curr_item = find_method_return_sym(id)) != NULL) { obj=subprogram; }
 else
 if (exist(ext_name,extvar)) obj=extvar;
 else
 if (!exist(id,obj)) enter(id,typ,obj,0); /* create a simple variable */

 storage_item = curr_item;

 if (obj == array) push_indices(storage_item); /* parse indices first! */
  
 /* assign it */
 if (!have_equal) insymbol();
 if (sym == equal) 
 { 
  if (storage_item->object != array)  /* get expression later! */
  {
   insymbol(); 
   exprtype = expr();
   if (exprtype == undefined) _error(0);   /* illegal syms? */
   storetype = assign_coerce(storage_item->type,exprtype);
   if (storetype == notype) 
       _error(4);   /* type mismatch */
  }

      if (obj != extvar)
      {
       /* get address of object */
       if (storage_item->object == subprogram) { oldlevel=lev; lev=ZERO; }

       gen_var_addr(storage_item, addrbuf);

       if (storage_item->object == subprogram) lev=oldlevel;
      }

      switch(storage_item->object)
      {
       case variable   :
        if (storage_item->type == stringtype)
  	   assign_to_string_variable(storage_item,MAXSTRLEN);
        else
	   gen_store_var(storage_item, addrbuf, "(sp)+");
	/* link function pointer to SUB if @SubName was assigned */
	if (last_addr_sub_sym != NULL && storage_item->type == longtype)
	{
	   storage_item->other = last_addr_sub_sym;
	   storage_item->dims = last_bind_bound_count;
	}
	last_addr_sub_sym = NULL;
	last_bind_bound_count = 0;
        break;

       case subprogram :   
	if (storage_item->address != extfunc)
	{
	  	if (storage_item->type == stringtype)
          	{
	   	  oldlevel=lev;
	   	  lev=ZERO; 
  	   	  assign_to_string_variable(storage_item,MAXSTRLEN);
           	  lev=oldlevel;
          	}
          	else
          	gen_pop(storage_item->type, addrbuf);
	}
	else
	{
		/* External subprogram being assigned a value */
		gen_pop(storage_item->type, "d0");
	}
        break;

	case extvar : if (storage_item->type == shorttype)
			/* short integer */
		      	gen("move.w","(sp)+",ext_name);
		      else
		      if (storage_item->type == stringtype)
		      {
			/* string (bounded) */
			gen("move.l","(sp)+","a1");
			gen("lea",ext_name,"a0");
			sprintf(buf,"#%ld",(long)storage_item->size);
			gen("move.l",buf,"d1");
			gen_rt_call("_strncpy");
		      }
		      else
			 /* long integer, single-precision */
			 gen("move.l","(sp)+",ext_name);
		      break;
	
	case array : 	get_abs_ndx(storage_item);
			
			/* save storage info in case it gets clobbered
			   by other arrays in expr()!! */
			gen("move.l","d7","_tmpelement");
			enter_BSS("_tmpelement","ds.l 1");

			/*if (storage_item->type == stringtype)
			{
			 gen("move.l","_stroffset","_tmpstroffset");
			 enter_BSS("_tmpstroffset","ds.l 1");
			}*/

			/* get expression */
   			insymbol(); 
			have_lparen=FALSE; /* may encounter another array */
   			exprtype = expr();
   			if (exprtype == undefined) 
			   _error(0);  /* illegal syms? */
   			storetype = assign_coerce(storage_item->type,exprtype);
   			if (storetype == notype) 
       			   _error(4);   /* type mismatch */
			
			/* restore storage item info */
			gen("move.l","_tmpelement","d7");

		        if (storage_item->type == stringtype)
			   assign_to_string_array(addrbuf, storage_item->numconst.longnum);
        		else
			{
			gen("move.l",addrbuf,"a0");
			gen_pop(storage_item->type, "0(a0,d7.L)");
			}
			break;
     }
 } else _error(5); /* '=' expected */
}  

void make_array_name(char *name, char *lab)
{
char num[20];
 
 strcpy(name,"_array");
 itoa(arraycount++,num,10);
 strcat(name,num);
 strcpy(lab,name);
 strcat(lab,":\0");
} 
 
void dim(void)
/* declare an array */
{
BOOL  dimmed=TRUE;
int   index;
int   arraytype;
char  arrayid[50];
SYM   *array_item;
char  buf[80],numbuf[80],addrbuf[80];
char  arrayname[80],arraylabel[80];
LONG  max_element,string_element_size;
BOOL  has_variable_dim;
BOOL  dimvar[MAXDIMS];
char  dimtmpname[MAXDIMS][20];
char  dimtmplabel[20];
int   i;

do
{
 arraytype = undefined;

 insymbol();

 /* type identifiers */
 if (sym == shortintsym || sym == longintsym || sym == addresssym ||
     sym == singlesym || sym == stringsym || sym == atomsym)
 {
  arraytype = sym_to_type(sym);
  insymbol();
 }

 if (sym == ident)
 {
  if (!exist(id,array))
  {
	dimmed=FALSE;
	strcpy(arrayid,id);
	if (arraytype == undefined) arraytype=typ;
  }
  else
     { _error(22); insymbol(); return; }  /* array already declared */

  insymbol();

  if (sym != lparen)
     _error(14);
  else
  {
   index=0;
   has_variable_dim = FALSE;
   do
   {
    insymbol();
    /* literal constant? */
    if ((sym == shortconst) && (shortval > 0))
    {
       dimsize[index] = shortval+1;
       dimvar[index] = FALSE;
       index++;
       insymbol();
    }
    else
    /* defined constant? */
    if ((sym == ident) && (exist(id,constant)))
    {
     if ((curr_item->type == shorttype) && (curr_item->numconst.shortnum > 0))
     {
        dimsize[index] = curr_item->numconst.shortnum+1;
        dimvar[index] = FALSE;
        index++;
     }
     else
        _error(23);
     insymbol();
    }
    else
    {
     /* Variable expression - evaluate at runtime */
     int dimtype;
     dimtype = expr();
     make_sure_short(dimtype);
     /* add 1 for 0-based indexing (DIM arr(n) means 0..n = n+1 elements) */
     gen("move.w","(sp)+","d0");
     gen("addq.w","#1","d0");
     /* store in temp BSS for later use */
     sprintf(dimtmpname[index],"_dimtmp%d",index);
     sprintf(dimtmplabel,"_dimtmp%d:",index);
     enter_BSS(dimtmplabel,"ds.w 1");
     gen("move.w","d0",dimtmpname[index]);
     dimsize[index] = 0;  /* sentinel: runtime-determined */
     dimvar[index] = TRUE;
     has_variable_dim = TRUE;
     index++;
     /* expr() already advanced sym past expression - do NOT insymbol() */
    }
   }
   while ((sym == comma) && (index < MAXDIMS));

   if (sym != rparen)
      _error(9);

   if (!dimmed)
   {
    enter(arrayid,arraytype,array,index-1);
    array_item = curr_item;

    if (has_variable_dim)
       array_item->dynamic_array = TRUE;

    /* For constant dims in a dynamic array, store values in temp BSS too */
    if (has_variable_dim)
    {
     for (i=0; i<index; i++)
     {
      if (!dimvar[i])
      {
       sprintf(dimtmpname[i],"_dimtmp%d",i);
       sprintf(dimtmplabel,"_dimtmp%d:",i);
       enter_BSS(dimtmplabel,"ds.w 1");
       sprintf(numbuf,"#%d",(int)dimsize[i]);
       gen("move.w",numbuf,dimtmpname[i]);
      }
     }
    }

    max_element = max_array_ndx(array_item); /* 0 for dynamic arrays */

    /* frame address to hold array pointer */
    gen_frame_addr(array_item->address, addrbuf);

    insymbol();

    /* specify size of string array elements with "SIZE"? */
    if (sym == sizesym && array_item->type == stringtype)
    {
     insymbol();
     if (sym == shortconst)
        string_element_size=(LONG)shortval;
     else
     if (sym == longconst)
        string_element_size=longval;
     else
     if (sym == ident && exist(id,constant))
     {
      if (curr_item->type == shorttype)
         string_element_size=(LONG)curr_item->numconst.shortnum;
      else
      if (curr_item->type == longtype)
         string_element_size=curr_item->numconst.longnum;
      else
          _error(4);
     }
     else
     if (sym == singleconst)
        _error(4);
     else
        _error(27);  /* numeric constant expected */

     if (string_element_size <= 0L) _error(41); /* non-positive string size */

     insymbol();
    }
    else
        string_element_size=MAXSTRLEN;

    if (has_variable_dim)
    {
     /*
     ** Dynamic array: runtime allocation via ALLOC.
     ** Not supported for module-level arrays.
     */
     LONG header_size, elem_size;
     int ndims;

     if (module_opt && lev == ZERO)
     {
      _error(104);  /* variable-sized arrays not allowed at module level */
     }
     else
     {
      ndims = index;  /* number of dimensions */
      header_size = (LONG)ndims * 2;

      /* Determine element size */
      if (array_item->type == stringtype)
         elem_size = string_element_size;
      else
      if (array_item->type == shorttype)
         elem_size = 2;
      else
         elem_size = 4;  /* long or single */

      /* Store string element size for runtime indexing */
      if (array_item->type == stringtype)
         array_item->numconst.longnum = string_element_size;

      /* Compute total elements at runtime: product of all dim sizes */
      gen("moveq","#1","d4");  /* d4 = total elements */
      for (i=0; i<ndims; i++)
      {
       sprintf(buf,"_dimtmp%d",i);
       gen("move.w",buf,"d3");
       gen_ext_to_long(FALSE,"d3");
       gen("move.l","d4","-(sp)");
       gen("move.l","d3","-(sp)");
       gen_rt_call("lmulu");
       gen_stack_cleanup(8);
       gen("move.l","d0","d4");
      }

      /* Compute data bytes: d4 * elem_size */
      sprintf(numbuf,"#%ld",elem_size);
      gen("move.l","d4","-(sp)");
      gen("move.l",numbuf,"-(sp)");
      gen_rt_call("lmulu");
      gen_stack_cleanup(8);
      /* d0 = data bytes */

      /* Add header size */
      sprintf(numbuf,"#%ld",header_size);
      gen("add.l",numbuf,"d0");

      /* Allocate via _ACEalloc(size, type) */
      gen("move.l","d0","-(sp)");
      gen("move.l","#9","-(sp)");  /* default memory type */
      gen_rt_call("_ACEalloc");
      gen_stack_cleanup(8);
      /* d0 = pointer to allocated block (or NULL) */

      /* Write dimension sizes into header */
      gen("movea.l","d0","a0");
      for (i=0; i<ndims; i++)
      {
       sprintf(buf,"_dimtmp%d",i);
       gen("move.w",buf,"(a0)+");
      }

      /* a0 now points past header = start of array data */
      /* Store data pointer in frame */
      gen("move.l","a0",addrbuf);
     }
    }
    else
    {
    /* Static array: existing BSS allocation path */

    /* record size of array in bytes (for SIZEOF)
       plus string element size */
    if (array_item->type == stringtype)
    {
       array_item->size = max_element * string_element_size;
       /* size of each string array element */
       array_item->numconst.longnum = string_element_size;
    }
    else
    if (array_item->type == shorttype)
       array_item->size = max_element*2;
    else
       /* long or single */
       array_item->size = max_element*4;

    /* specify ADDRESS? */
    if (sym != addresssym)
    {
     /* set up BSS object for array */

     if (array_item->type == stringtype)
        strcpy(buf,"ds.b ");
     else
     if (array_item->type == shorttype)
        strcpy(buf,"ds.w ");
     else
        /* long or single */
        strcpy(buf,"ds.l ");

     if (array_item->type == stringtype)
        ltoa(max_element*string_element_size,numbuf,10);
     else
        ltoa(max_element,numbuf,10);

     strcat(buf,numbuf);
     make_array_name(arrayname,arraylabel);

     /* create the BSS object for array data */
     enter_BSS(arraylabel,buf);

     /*
     ** For module-level arrays in external modules (-m flag),
     ** use DATA section pointer instead of frame-relative.
     ** DATA is initialized at link time, so no runtime init code needed.
     ** This fixes the bug where A4 is uninitialized in modules.
     */
     if (module_opt && lev == ZERO)
     {
      /* Create DATA pointer variable for array */
      char ptr_name[80], ptr_label[80], data_literal[80];

      strcpy(ptr_name, arrayname);
      strcat(ptr_name, "_ptr");
      strcpy(ptr_label, ptr_name);
      strcat(ptr_label, ":");

      /* Create DATA entry: _arrayN_ptr: dc.l _arrayN
      ** This is initialized at link time with the array address */
      strcpy(data_literal, "dc.l ");
      strcat(data_literal, arrayname);
      enter_DATA(ptr_label, data_literal);

      /* No code generation needed - DATA is initialized at link time */

      /* Store pointer name in libname field for later access */
      array_item->libname = (char *)alloc(strlen(ptr_name)+1, MEMF_ANY);
      if (array_item->libname != NULL)
         strcpy(array_item->libname, ptr_name);

      /* Mark as module array with special address value */
      array_item->address = -32767;
     }
     else
     {
      /* Normal: store address of array in stack frame */
      gen("pea",arrayname,"  ");
      gen("move.l","(sp)+",addrbuf);
     }
    }
    else
    {
     /* push specified array start address */
     insymbol();
     if (expr() != longtype)
        _error(4);
     else
     {
         /*
         ** For module-level arrays with ADDRESS in external modules,
         ** also use BSS pointer storage.
         */
         if (module_opt && lev == ZERO)
         {
          /* Create BSS pointer variable */
          char ptr_name[80], ptr_label[80];

          make_array_name(arrayname, arraylabel);
          strcpy(ptr_name, arrayname);
          strcat(ptr_name, "_ptr");
          strcpy(ptr_label, ptr_name);
          strcat(ptr_label, ":");

          /* Create BSS for pointer: _arrayN_ptr: ds.l 1 */
          enter_BSS(ptr_label, "ds.l 1");

          /* Store the address expression result in pointer */
          gen("move.l", "(sp)+", ptr_name);

          /* Store pointer name for later access */
          array_item->libname = (char *)alloc(strlen(ptr_name)+1, MEMF_ANY);
          if (array_item->libname != NULL)
             strcpy(array_item->libname, ptr_name);

          /* Mark as module array */
          array_item->address = -32767;
         }
         else
         {
          /* Normal: store address of array in stack frame */
          gen("move.l","(sp)+",addrbuf);
         }
     }
    }
    } /* end static array path */
   }
  }
 }
 else _error(7);
 }
 while (sym == comma);
}

/* --------------- */
/* INPUT functions */
/* --------------- */

void input(void)
{
int  inptype;
char addrbuf[80];
SYM  *storage;

 if ((sym != comma) && (sym != semicolon) && (sym != ident)) 
 {
  /* print a string constant? */
  inptype=expr();
  if ((inptype == stringtype) && (lastsym == stringconst))
  {
   gen_rt_call("_Ustringprint");
   gen_stack_cleanup(4);
  }
  else _error(18); 
 }

 do
 { 
  /* ";" or "," -> "?" */
  if ((sym == comma) || (sym == semicolon))
  {
   if (sym == semicolon) 
      { gen_printcode(QUN_CODE); gen_printcode(SPACE_CODE); }
   insymbol();
  }
  else { gen_printcode(QUN_CODE); gen_printcode(SPACE_CODE); }

  /* allocate variable storage, call _input* and store value in variable */
  if ((sym == ident) && (obj == variable))
  {
   if ((!exist(id,obj)) && (!exist(id,array)))
      enter(id,typ,obj,0);  /* allocate storage for a simple variable */

   storage = curr_item;

   gen_frame_addr(storage->address, addrbuf);

   /* ALL data types need a temporary string */
   make_temp_string();
   if (storage->type != stringtype)
   	gen("lea",tempstrname,"a1");
   else
	gen("pea",tempstrname,"  ");

   /* When storing an input value into an array element, must save
      value (d0) first, since array index calculation may be corrupted
      if index has to be coerced from float to short.
   */

   switch(storage->type)
   {
    case shorttype  : gen_rt_call("_inputshort");

		      if (storage->object == variable)
			 gen_store_var(storage, addrbuf, "d0");
		      else
	 		 if (storage->object == array)
			 {
			  gen("move.w","d0","_short_input_temp");
			  point_to_array(storage,addrbuf);
			  gen("move.w","_short_input_temp","0(a2,d7.L)");
			  enter_BSS("_short_input_temp:","ds.w 1");
			 }

		      break;

    case longtype   : gen_rt_call("_inputlong");

		      if (storage->object == variable)
			 gen_store_var(storage, addrbuf, "d0");
		      else
	 		 if (storage->object == array)
			 {
			  gen("move.l","d0","_long_input_temp");
			  point_to_array(storage,addrbuf);
			  gen("move.l","_long_input_temp","0(a2,d7.L)");
			  enter_BSS("_long_input_temp:","ds.l 1");
			 }

		      break;

    case singletype : gen_rt_call("_inputsingle");

		      if (storage->object == variable)
			 gen_store_var(storage, addrbuf, "d0");
		      else
	 		 if (storage->object == array)
			 {
			  gen("move.l","d0","_long_input_temp");
			  point_to_array(storage,addrbuf);
			  gen("move.l","_long_input_temp","0(a2,d7.L)");
			  enter_BSS("_long_input_temp:","ds.l 1");
			 }

		      enter_XREF("_MathBase"); /* need math libs */
		      enter_XREF("_MathTransBase");
		      break;

    case stringtype : gen_rt_call("_Ustringinput");

		      if (storage->object == variable)
  	   		 assign_to_string_variable(storage,MAXSTRLEN);
		      else
	 		 if (storage->object == array)
			 {
			  point_to_array(storage,addrbuf);
			  assign_to_string_array(addrbuf, storage->numconst.longnum);
			 }

		      break;
   }
  } else _error(19);

 insymbol();
 if (sym == lparen && storage->object != array) 
    _error(71);  /* undeclared array */
 }
 while ((sym==comma) || (sym==semicolon) || (sym==ident));
}

void point_to_array(SYM *storage, char *addrbuf)
{

    /* get absolute index of array element */
    have_lparen=FALSE;
    push_indices(storage);
    get_abs_ndx(storage);

    if (storage->type != stringtype)
       gen("move.l",addrbuf,"a2");  /* --> pointer to start of array <-- */
}

/* -------------- */
/* DATA functions */
/* -------------- */

void make_data_const(char *string)
{
char *strbuf,buf[MAXSTRLEN];

 /* actual string constant */
 strbuf=(char *)alloc(strlen(string)+10,MEMF_ANY); 
                             /* +10 is for string_const_start/end (9) & '\0' */ 
 strcpy(strbuf,string_const_start);
 strcat(strbuf,string);
 strcat(strbuf,string_const_end);
 enter_BASDATA(strbuf);
 /*FreeMem(strbuf,strlen(string)+10);*/
}

void get_data(void)
{
/* parse a line of BASIC DATA */
char  fnumbuf[40];
float signf;
FLOAT_BITS u;

 do
 {
  signf = 1.0f;

  insymbol();

  /* arithmetic sign? */
  if ((sym == minus) || (sym == plus))
  {
   if (sym == minus) signf = -1.0f;
   insymbol();
   if ((sym == ident) || (sym == stringconst)) _error(27);
  }

  if (sym == ident) make_data_const(ut_id);
  else
   if (sym == stringconst) make_data_const(stringval);
   else
    if (sym == singleconst)
    {
     u.f = singleval * signf;
     sprintf(fnumbuf,"%lx",u.l);
     make_data_const(fnumbuf);
    }
    else
     if (sym == longconst)
     {
      u.f = (float)longval * signf;
      sprintf(fnumbuf,"%lx",u.l);
      make_data_const(fnumbuf);
     }
     else
     if (sym == shortconst)
     {
      u.f = (float)shortval * signf;
      sprintf(fnumbuf,"%lx",u.l);
      make_data_const(fnumbuf);
     }
     else _error(26);  /* constant expected */

   insymbol();
  }
  while (sym == comma);
}

void read_data(void)
{
char addrbuf[80];
SYM  *storage;
 
/* read a value from the DATA list into a variable or array element */

 readpresent=TRUE;
 
 do
 {
  insymbol();
  
  if ((sym == ident) && (obj == variable))
  {
   if ((!exist(id,obj)) && (!exist(id,array)))
      enter(id,typ,obj,0);  /* allocate storage */

   storage=curr_item;  /* save storage item information */

   gen_frame_addr(storage->address, addrbuf);

   /* is it an array? (this must already have been dimensioned!) */
   if (storage->object == array)
   {
    /* get absolute index of array element */
    have_lparen=FALSE;
    push_indices(storage);
    get_abs_ndx(storage);

    /* --> get pointer to start of array <-- */
    if (storage->type != stringtype)
       gen("move.l",addrbuf,"a2");  
   }

   /* get next item from DATA list */
   if (typ != stringtype) 
      gen("move.l","_dataptr","a1");   /* for _htol */

   switch(storage->type)
   {
    case stringtype :	gen("move.l","_dataptr","-(sp)"); /* addr of source */

			if (storage->object == variable)
  	   		   assign_to_string_variable(storage,MAXSTRLEN);
			else
			   if (storage->object == array)
			      assign_to_string_array(addrbuf, storage->numconst.longnum);
			break;

    case singletype :   gen_rt_call("_htol"); /* return LONG from (a1) */
			if (storage->object == variable)
			   gen_store_var(storage, addrbuf, "d0");
 			else
			    if (storage->object == array)
			       gen("move.l","d0","0(a2,d7.L)");
			break;

    case longtype   :	gen_rt_call("_htol");
			gen("move.l","d0","-(sp)");
			make_integer(singletype);
			if (storage->object == variable)
			   gen_store_var(storage, addrbuf, "(sp)+");
	 		else
			    if (storage->object == array)
			       gen("move.l","(sp)+","0(a2,d7.L)");
			break;

    case shorttype   :	gen_rt_call("_htol");
			gen("move.l","d0","-(sp)");
			make_sure_short(singletype);
			if (storage->object == variable)
			   gen_store_var(storage, addrbuf, "(sp)+");
	 		else
			    if (storage->object == array)
			       gen("move.w","(sp)+","0(a2,d7.L)");
			break;
   }
  } 
  else _error(19);  /* variable expected */ 			
			
  /* advance to next DATA item */
  gen("move.l","_dataptr","a2");
  gen_rt_call("_strlen");
  gen("addq","#1","d0");  /* include EOS in length */
  gen("move.l","_dataptr","d1");
  gen("add.l","d0","d1");
  gen("move.l","d1","_dataptr");

  insymbol();
  if (sym == lparen && storage->object != array) 
     _error(71);  /* undeclared array */  
 }
 while (sym == comma);
}
