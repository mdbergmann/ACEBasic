/* ACE linked library module: BIN$, OCT$ 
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
     Date: 29th June 1993
*/

char *base(n,buf,radexp)
long n;
char *buf;
long radexp;
{
long q,r,i,cc=-1;
static char tmp[32];
/* convert a long integer to a 
   string of base 2^radexp */

 if (n == 0L) 
    { buf[0] = '0'; buf[1] = '\0'; }
 else
 {
  while (n != 0)
  {
   q = n >> radexp;		/* quotient = number div 2 */
   r = n - (q << radexp); 	/* remainder = quotient mod 2 */
   n >>= radexp;			/* number = number div 2 */
   tmp[++cc] = '0'+r; 
  }
  /* reverse digits */
  for (i=cc;i>=0;i--) buf[cc-i] = tmp[i];
  buf[cc+1] = '\0';
 }           

 return(buf);
}
