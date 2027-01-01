/* 
** ACE -- CLI/Shell command line argument functions: 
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
**	  parse_cli_args -- parses raw command line buffer, counts arguments
**   		            and creates a buffer of NULL terminated arguments.
**
**     	  arg	         -- copies the Nth command line argument to the 
**		            specified buffer. 
**
**	  argcount       -- returns the number of command line arguments.
**
** Author: David J Benn
**   Date: 6th June 1993,
**	   24th August 1994,
**	   10th September 1994
*/

#include <exec/types.h>
#include <exec/memory.h>
#include <libraries/dos.h>
#include <libraries/dosextens.h>
#include "lib_protos.h"

#define QUOTE '"'

/* CLI/shell Process address */
extern struct Process *TaskAddress;

/* raw command line data */
extern char *cmdbuf;
extern long cmdlen;

/* final command line argument data */
char   *argbuf=NULL;
static long nargs=0L;
static char *argptrs[32];

void parse_cli_args()
{
char *src,*dest;
long nchars;

 /* 
 ** This function takes a source buffer consisting of
 ** the characters following a CLI command and converts
 ** it into a series of discrete arguments. An array of
 ** pointers is set to hold the start address of each 
 ** of up to 32 such arguments. 
 */ 

 /* 
 ** Allocate memory for arg buffer; allocating
 ** at least as much memory as there is in the
 ** source buffer will guarantee enough space
 ** is set aside for the arguments.
 ** There is a space before the first character
 ** which makes up for the lack of a terminating 
 ** NULL in the string.
 */
 argbuf = (char *)AllocMem(cmdlen,MEMF_ANY);
 if (argbuf == NULL) return;

 /* point to source and target buffers */
 src = cmdbuf;
 dest = argbuf;
 
 /* number of characters in buffer */
 nchars = cmdlen;

 while (nchars > 0)
 { 
  /* skip whitespace */
  while (*src <= ' ' && nchars > 0) { ++src; --nchars; }
 
  /* end of CLI buffer? */
  if (nchars == 0) return;

  /* increment argument counter */
  ++nargs;

  /* record pointer to start of this argument */
  if (nargs <= 32) argptrs[nargs-1] = dest;

  /* get quoted argument? */
  if (*src == QUOTE)
  {
   ++src; --nchars; /* skip first quote */
   while (*src != QUOTE && nchars > 0) { *dest++ = *src++; --nchars; }
   *dest++ = '\0';
   if (*src == QUOTE) { ++src; --nchars; } /* skip second quote */
  }
  else
  {
   /* get unquoted argument */
   while (*src > ' ' && nchars > 0)  { *dest++ = *src++; --nchars; }
   *dest++ = '\0';
  }
 }
}

char *arg(buf,n)
char *buf;
long n;
{
long   length,i;
char   *src,*dest;
struct CommandLineInterface *cli;

/* Return the Nth command line argument 
   or the CLI/shell command name in the 
   specified buffer. 
 */

 if (n == 0)
 {
  /* return command name */
  cli = (struct CommandLineInterface *) ((long)TaskAddress->pr_CLI << 2);
  src = (char *) ((long)cli->cli_CommandName << 2);
  length = (long)src[0];
  src++;  /* skip past BCPL string character count */
  dest = buf;
  for (i=1;i<=length;i++) *dest++ = *src++;
  *dest = '\0';
 }
 else
 if (n > nargs || argbuf == NULL) 
    /* not N arguments or arg buffer not allocated -> NULL string */ 
    buf[0] = '\0';
 else
 {
  /* get Nth argument via O(1) pointer lookup */
  src = argptrs[n-1];
  dest = buf;
  while (*dest++ = *src++);
 }

 return(buf);
}

long argcount()
{
 /* Returns the number of command line arguments. */
 return(nargs);
}
