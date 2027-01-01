/* << ACE >>
**
** -- Amiga BASIC Compiler --
**
** ** Compiler version info' ***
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
**   Date: 24th,29th July 1994,
**	   3rd,10th,19th,20th,22nd,28th August 1994,
**	   1st,3rd,4th,9th-12th,17th September 1994,
**	   1st,2nd October 1994,
**	   5th,11th,12th March 1995,
**	   7th,8th August 1995,
**	   6th October 1995,
**	   6th,7th November 1995,
**	   10th March 1996,
**	   9th September 1996
*/

/* version string for AmigaDOS VERSION command */
static 	char 	*ace_ver = "$VER: ACE 3.1.0 (31.12.26)";

/* version number for display */
static  char	*version_string = "3.1.0";

char	*version()
{
/*
** Returns compiler version information.
*/
	return version_string;
}
 
 
 
 
