/* main ACE linked library module: buffered file functions.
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

       fgets: get at most n chars from iop (also returns string or NULL). 
    fgetline: get at most n chars from iop but don't include the final '\n'.
   fgetchars: get at most n chars from iop including '\n's.
  fgetseqfld: get the next sequential field in the specified file.

   fgets() was taken from K&R, 2nd ed., pg 165
   for use in db.lib

   fgetline(), fgetchars() and fgetseqfld() are variations on fgets().
 
   Date: 4th-6th January 1993
*/

#include "lib_protos.h"

#define EOF	(-1L)
#ifndef NULL
#define NULL	(0L)
#endif

extern long Read();
extern long Seek();

#define OFFSET_CURRENT 0

char *fgets(s,n,iop)
char *s;
unsigned long n;
unsigned long iop;
{
long nread;
char *p;

 nread = Read(iop, s, n - 1);
 if (nread <= 0) {
     *s = '\0';
     return NULL;
 }

 /* scan for newline */
 for (p = s; p < s + nread; p++) {
     if (*p == '\n') {
         p++;  /* keep the newline */
         /* seek back past unread portion */
         Seek(iop, (long)(p - s - nread), OFFSET_CURRENT);
         *p = '\0';
         return s;
     }
 }
 /* no newline found: EOF before line end */
 s[nread] = '\0';
 return s;
}

void fgetline(s,n,iop)
char *s;
unsigned long n;
unsigned long iop;
{
long nread;
char *p;

 nread = Read(iop, s, n - 1);
 if (nread <= 0) {
     *s = '\0';
     return;
 }

 /* scan for newline */
 for (p = s; p < s + nread; p++) {
     if (*p == '\n') {
         /* seek back past unread portion */
         Seek(iop, (long)((p - s) + 1 - nread), OFFSET_CURRENT);
         *p = '\0';
         return;
     }
 }
 /* no newline found: EOF before line end */
 s[nread] = '\0';
}

void fgetchars(s,n,iop)
char *s;
unsigned long n;
unsigned long iop;
{
long nread;

 nread = Read(iop, s, n - 1);
 if (nread <= 0) {
     *s = '\0';
     return;
 }
 s[nread] = '\0';
}

void fgetseqfld(s,n,iop)
char *s;
unsigned long n;
unsigned long iop;
{
int  c;
char *cs;

 cs = s;

 --n;

 /* skip whitespace (incl. LF) and commas
    (latter from after a quote-delimited string) */
 while ((c = fgetc(iop)) != EOF && (c <= ' ' || c == ','));

 /* quote-delimited string? */
 if (n > 0 && c == '"')
 {
  do
  {
   c = fgetc(iop);
   if (c != '"' && c != EOF) *cs++=c;
  }
  while (--n > 0 && c != '"' && c != EOF);

  *cs='\0';

  fgetc(iop);	/* - Assume next character is EOF, whitespace or comma.
		   - The next test for EOF by ACE or this function will
		     be positive if we're now at EOF. This prevents ACE
		     from trying to read another line (say in a WHILE loop)
		     and getting NULL strings.
		*/

  return;
 }

 /* get the next field: could be a non-delimited string, integer or float */
 while (n > 0 && c != EOF)
 {
     if ((*cs++ = c) <= ' ' || c == ',')
        break;	/* delimiters are: whitespace (incl. LF), comma */

     --n;

     c = fgetc(iop);
 }

 if (cs != s) --cs;  /* overwrite the delimiter */
 *cs = '\0';
}
