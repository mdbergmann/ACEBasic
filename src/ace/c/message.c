/*
** ACE Message Ports.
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
**   Date: 15th February 1994,
**	   22nd August 1994,
**	   1st September 1994
*/

#include "acedef.h"

/* externals */
extern	int	sym;
extern	int	typ;
extern	int	obj;
extern	int	lev;
extern	char	id[MAXIDSIZE];
extern	SYM	*curr_item;

/* functions */
void	message_open()
{
/* 
** MESSAGE OPEN [#]channel,port-name,mode
*/
int	mtype;

	insymbol();

	if (sym == hash) insymbol();

	mtype = expr();

	if (mtype == stringtype)
		_error(4);
	else
	{
		/* channel */
		if (make_integer(mtype) == shorttype) make_long();
		
		if (sym != comma) 
			_error(16);
		else
		{
			/* port-name */
			insymbol();
			if (expr() != stringtype)
				_error(4);
			else
			{
				if (sym != comma)
					_error(16);
				else
				{
					/* mode (r,R,w,W) */
					insymbol();
					if (expr() != stringtype)
						_error(4);
					else
					{
					  /* call function */
					  gen_rt_call("_MessageOpen");
					  gen_stack_cleanup(12);
					}				
				}
			}
		} 
			
	}
}

void	message_read()
{
/* 
** MESSAGE READ [#]channel,message-string
*/
int	mtype;
SYM	*storage;
char	addrbuf[40];

	insymbol();

	if (sym == hash) insymbol();

	mtype = expr();

	if (mtype == stringtype)
		_error(4);
	else
	{
		/* channel */
		if (make_integer(mtype) == shorttype) make_long();
		
		if (sym != comma) 
			_error(16);
		else
		{
  			/*
			** Message string. 
			*/
  			insymbol();						
  			if (sym == ident && obj == variable)
  			{
   				/* 
				** If string variable/array doesn't exist, 
				** create a simple variable.
				*/
   				if (!exist(id,variable) && !exist(id,array)) 
   				{
    					/* 
					** Allocate a simple string variable.
					*/
    					enter(id,typ,obj,0);
    					enter_DATA("_nullstring:","dc.b 0");
    					gen("pea","_nullstring","  ");
    					assign_to_string_variable(curr_item,
								  MAXSTRLEN);
   				}

   				storage = curr_item;

   				/* 
				** Is it a string variable or array? 
				*/
   				if (storage->type != stringtype) _error(4);
   				else    
   				{
    					/* 
					** Get address of string pointed to 
					** by variable/array element.
					*/
    					gen_frame_addr(storage->address,addrbuf);

    					/*
					** Pass string address to function 
					** (on stack).
					*/
    					if (storage->object == array)
    					{
     						point_to_array(storage,addrbuf);
     						gen("move.l",addrbuf,"d0");
     						gen("add.l","d7","d0");
     						gen("move.l","d0","-(sp)");
    					}
     					else
      	 					gen("move.l",addrbuf,"-(sp)");

    					insymbol();

					/* call function */
					gen_rt_call("_MessageRead");
					gen_stack_cleanup(8);
				}
			}
			else
			    _error(19);  /* variable or array expected */
		}   
			
	}
}

void	message_write()
{
/* 
** MESSAGE WRITE [#]channel,message-string
*/
int	mtype;

	insymbol();

	if (sym == hash) insymbol();

	mtype = expr();

	if (mtype == stringtype)
		_error(4);
	else
	{
		/* channel */
		if (make_integer(mtype) == shorttype) make_long();
		
		if (sym != comma) 
			_error(16);
		else
		{
			/* message-string */
			insymbol();
			if (expr() != stringtype)
				_error(4);
			else
			{
				/* call function */
				gen_rt_call("_MessageWrite");
				gen_stack_cleanup(8);
			}
		} 
			
	}
}

void	message_wait()
{
/* 
** MESSAGE WAIT [#]channel
*/
int	mtype;

	insymbol();

	if (sym == hash) insymbol();

	mtype = expr();

	if (mtype == stringtype)
		_error(4);
	else
	{
		/* channel */
		if (make_integer(mtype) == shorttype) make_long();

		/* call function */
		gen_rt_call("_MessageWait");
		gen_stack_cleanup(4);
	}
}

void	message_clear()
{
/* 
** MESSAGE CLEAR [#]channel
*/
int	mtype;

	insymbol();

	if (sym == hash) insymbol();

	mtype = expr();

	if (mtype == stringtype)
		_error(4);
	else
	{
		/* channel */
		if (make_integer(mtype) == shorttype) make_long();

		/* call function */
		gen_rt_call("_MessageClear");
		gen_stack_cleanup(4);
	}
}

void	message_close()
{
/* 
** MESSAGE CLOSE [#]channel
*/
int	mtype;

	insymbol();

	if (sym == hash) insymbol();

	mtype = expr();

	if (mtype == stringtype)
		_error(4);
	else
	{
		/* channel */
		if (make_integer(mtype) == shorttype) make_long();

		/* call function */
		gen_rt_call("_MessageClose");
		gen_stack_cleanup(4);
	}
}

void	message()
{
/* 
** MESSAGE OPEN|CLOSE|READ|WRITE|WAIT|CLEAR
*/

	insymbol();

	switch(sym)
	{
		case opensym	: message_open(); break;
		case closesym	: message_close(); break;

		case readsym	: message_read(); break;
		case writesym	: message_write(); break;

		case waitsym	: message_wait(); break;
		case clearsym	: message_clear(); break;

		default		: _error(77); break;	
	}	
}
