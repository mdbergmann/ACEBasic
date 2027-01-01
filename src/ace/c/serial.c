/* << ACE >>

   -- Amiga BASIC Compiler --

   ** Parser: serial port commands **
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
     Date: 5th,6th September 1993
*/

#include "acedef.h"

/* externals */
extern	int	sym;
extern	int	lev;
extern	int	obj;
extern	int	typ;
extern	SYM	*curr_item;
extern	char   	id[MAXIDSIZE]; 

/* functions */
void serial_command()
{
/* parse a serial command */

 insymbol();
 
 switch(sym)
 {
  	case opensym:	open_serial();				
			break;

  	case closesym:	close_serial();				
			break;

  	case readsym:	read_serial();				
			break;

  	case writesym:	write_serial();				
			break;

	default:	_error(75);	/* open,close etc expected */
			break;
 }
}

void open_serial()
{
/* open a channel to a serial port.
    
   SERIAL OPEN [#] channel,unit,baud,"N|E|O|M|S<d><s>[A][X]"[,size][,name]

   where: 	channel	= unique channel number 
		unit	= unit of serial device to use
		baud	= baud rate
		NEOMS 	= parity: None, Even, Odd, Mark, Space
		<d>	= # of data bits (1 digit)
		<s>	= # of stop bits (1 digit)
		A	= serial device will use ALL 7 port wires
		X 	= sets Xon/Xoff mode
		size	= size of serial buffer
		name	= name of serial device		
 */

 insymbol();

 if (sym == hash) insymbol();	/* # */

 if (make_integer(expr()) == shorttype) make_long();	/* channel */ 
	 	 
 if (sym != comma) _error(16);
 else
 {  
  insymbol();
  if (make_integer(expr()) == shorttype) make_long();	/* unit */ 
	 	 
  if (sym != comma) _error(16);
  else
  {
   insymbol();
   if (make_integer(expr()) == shorttype) make_long();	/* baud */ 
	 	 
   if (sym != comma) _error(16);
   else
   {
    insymbol();
    if (expr() != stringtype) _error(4);	/* parameter string */
    else
    {
     /* optional serial READ buffer size */
     if (sym == comma)
     {
      insymbol();
      if (sym != comma)
      {
         if (make_integer(expr()) == shorttype) 
	    make_long(); 			/* Read buffer size */ 
      }
      else
	 gen("move.l","#512","-(sp)");		/* defaults to 512 bytes */	
     }	
     else 
         gen("move.l","#512","-(sp)");		/* defaults to 512 bytes */

     /* optional serial device name */
     if (sym == comma)
     {
      insymbol();
      if (expr() != stringtype) _error(4);	/* serial device name */
     }
     else
	 gen("move.l","#0","-(sp)");		/* defaults to NULL */

     /* call open_serial function */
     gen_rt_call("_OpenSerial");
     gen_stack_cleanup(24);      
    }
   }
  }
 }
} 

void close_serial()
{
/* close a channel to a serial port. 

   SERIAL CLOSE [#] channel
*/

 insymbol();

 if (sym == hash) insymbol();	/* # */

 if (make_integer(expr()) == shorttype) make_long();	/* channel */ 
	 	 
 gen_rt_call("_CloseSerial");
 gen_stack_cleanup(4); 
}

void read_serial()
{
SYM  *storage;
char addrbuf[40];

/* read a specified number of bytes into a buffer.

   SERIAL READ [#] channel,buffer,length
*/

 insymbol();

 if (sym == hash) insymbol();	/* # */

 if (make_integer(expr()) == shorttype) make_long();	/* channel */ 

 if (sym != comma) _error(16);
 else
 {
  insymbol();						
  if (sym == ident && obj == variable)			/* buffer */
  {
   /* if string variable/array doesn't exist, create a simple variable */
   if (!exist(id,variable) && !exist(id,array)) 
   {
    /* allocate a simple string variable */
    enter(id,typ,obj,0);
    enter_DATA("_nullstring:","dc.b 0");
    gen("pea","_nullstring","  ");
    assign_to_string_variable(curr_item,MAXSTRLEN);
   }

   storage=curr_item;

   /* is it a string variable or array? */
   if (storage->type != stringtype) _error(4);
   else    
   {
    /* get address of string pointed to by variable/array element */
    gen_frame_addr(storage->address,addrbuf);

    /* pass string address to function (on stack) */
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
    if (sym != comma) _error(16);
    else
    {	 
     insymbol();
     if (make_integer(expr()) == shorttype) make_long();  	/* length */ 

     /* call serial_read function */
     gen_rt_call("_ReadSerial");
     gen_stack_cleanup(12);
    }
   }
  }
  else _error(19); /* variable (or array) expected */      
 }
 insymbol();
}

void write_serial()
{
/* write a specified number of bytes from a buffer.

   SERIAL WRITE [#] channel,buffer,length
*/

 insymbol();

 if (sym == hash) insymbol();	/* # */

 if (make_integer(expr()) == shorttype) make_long();	/* channel */ 

 if (sym != comma) _error(16);
 else
 {
  insymbol();
  if (expr() != stringtype) _error(4);			/* buffer */
  else
  {   	 
   if (sym != comma) _error(16);
   else
   {	 
    insymbol();
    if (make_integer(expr()) == shorttype) make_long();	/* length */ 

    /* call serial_write function */
    gen_rt_call("_WriteSerial");
    gen_stack_cleanup(12);
   }	 	 
  }
 }
}
