/* << ACE >> - db.lib module: C string functions.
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
**  Author: David J Benn
**    Date: 19th,20th March 1994,
**	    17th October 1996
*/

#include <exec/types.h>

/* functions */

void stringcopy(a,b)
char *a,*b;
{
 	/* copy contents of b to a */

	while (*a++ = *b++);
}

ULONG stringlength(a)
char *a;
{
long i=0;

	/* return length of a */

	while (a[i]) i++;
	return(i);			
}

LONG stringcompare(s,t)
char *s,*t;
{
	/* lexicographical comparison of 2 strings */

	while (s && t && *s == *t)
	{
		if (!*s) return(0);  /* EOS */
		s++;
		t++;
	}

	/* if either string is null treat as if it were "" ? */

	if (s && !t) 
		return(*s);   /* ie. *s - 0 */
	else
	if (!s && t) 
		return(0 - *t);
	else
		return(*s - *t);
}
