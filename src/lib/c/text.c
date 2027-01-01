/*
** ACE db.lib module: change text style or font.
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
**   Date: 31st January 1994,
**	   1st,6th February 1994,
**	   20th March 1994,
**	   20th,28th August 1994,
**	   10th September 1994,
**	   17th October 1996
*/

#include <exec/types.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include "lib_protos.h"

#define	CLEARED_ANY_MEM 7L

/* Globals */
struct Library 	*DiskfontBase;	

/* Externals */
extern 	struct 	RastPort *RPort;
extern	UBYTE	IntuiMode;

/* External Functions */
extern 	void 	stringcopy();
extern 	ULONG 	stringlength();
extern	LONG	stringcompare();
extern	void	*alloc();

/* Functions */
void change_text_style(style)
LONG style;
{
/*
** Change the text style for the current rastport or console window.
*/
	
	if (IntuiMode)
	{
		/* plain, underlined, bold, italic, extended */	
		SetSoftStyle(RPort,style,(ULONG)AskSoftStyle(RPort));
	}
	else
	/* plain, underlined, bold, italic */
	if (style >= 0 && style <= 7)
	{
		/* 
		** Reset console text styles to plain.
		** A style of zero will do ONLY this.
		*/
		putchar(27);
		printf("[0m");

		/* underlined */
		if (style & 1) { putchar(27); printf("[4m"); }

		/* bold */
		if (style & 2) { putchar(27); printf("[1m"); }

		/* italic */
		if (style & 4) { putchar(27); printf("[3m"); }
	}
}

void change_text_font(size,name)
LONG size;
char *name;
{
/*
** Change the font for the current output window's rastport 
** (intuition windows ONLY).
*/
char	*tmp,*font;
struct 	TextAttr myFont;
struct 	TextFont *FontPtr;

	DiskfontBase = (struct Library *)
			OpenLibrary("diskfont.library",0L);

	if (DiskfontBase)
	{
		/* append ".font" to name if not present */
		font = (char *)alloc(CLEARED_ANY_MEM,stringlength(name)+6);

		stringcopy(font,name);
		tmp = font;
		while (*tmp && *tmp != '.') tmp++;
		if (stringcompare(tmp,".font") != 0)
		   stringcopy(tmp,".font");

		/* set up TextAttr structure */
		myFont.ta_Name 	= (STRPTR)font;
		myFont.ta_YSize	= (UWORD)size;
		myFont.ta_Style	= 0;
		myFont.ta_Flags	= 0;

		/* attempt to open font */
		FontPtr = (struct TextFont *)OpenDiskFont(&myFont);

		/* set new font and close old one */
		if (FontPtr)
		{
			CloseFont(RPort->Font);
			SetFont(RPort,FontPtr);
		}

		/* cleanup */
		CloseLibrary(DiskfontBase);
	}
}
