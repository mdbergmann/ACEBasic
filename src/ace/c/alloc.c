/* 
** Unix-style hassle free memory allocation
** via Intuition's Alloc/FreeRemember functions.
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
** Call alloc/sym_alloc for each memory allocation request.
**
** Call free_alloc/free_sym_alloc once at the end of a program
** run or when the symbol table for the current level is finished
** with.
**
** This module also contains functions for allocating and freeing 
** memory for ACE's assembly code generation.
**
** Author: David J Benn
**   Date: 30th June 1993, 
**	   1st July 1993, 
**    	   16th December 1993,
**	   7th,8th January 1994
*/
	
#include <acedef.h>
#include <intuition/intuition.h>

/* external variables */
extern	int	lev;

/* local variables */
struct Remember *GenRememberList = NULL;
struct Remember *SymRememberList[2] = { NULL, NULL };

/* protos */
void *malloc();

/* functions */
void *alloc(bytes,flags)
ULONG bytes,flags;
{
/* allocate memory as requested */

 return((void *)AllocRemember(&GenRememberList,bytes,flags));     
}

void *sym_alloc(bytes,flags)
ULONG bytes,flags;
{
/* allocate memory for current level's symbol table as requested */

 return((void *)AllocRemember(&SymRememberList[lev],bytes,flags));     
}

void free_alloc()
{
/* free all memory allocated by alloc */

 if (GenRememberList != NULL) 
 {
	puts("freeing memory...");
	FreeRemember(&GenRememberList,TRUE);
	GenRememberList = NULL;
 }
}

void free_sym_alloc()
{
/* free all memory allocated by sym_alloc for current level */

 if (SymRememberList[lev] != NULL) 
 {
	FreeRemember(&SymRememberList[lev],TRUE);
	SymRememberList[lev] = NULL;
 }
}

CODE  *alloc_code(opcode,srcopr,destopr)
char  *opcode,*srcopr,*destopr;
{
/*
** Allocate memory for a CODE node plus its 
** opcode, srcopr and destopr fields.
**
** If an allocation fails, any memory 
** allocated is freed and a NULL CODE 
** pointer is returned.
*/
CODE  *cnode;
ULONG opcode_size,srcopr_size,destopr_size;

  /* node */
  if ((cnode=(CODE *)malloc(sizeof(CODE))) == NULL) return(NULL);

  /* opcode,srcopr,destopr */
  opcode_size  = strlen(opcode)+1;
  srcopr_size  = strlen(srcopr)+1;
  destopr_size = strlen(destopr)+1;

  if ((cnode->opcode=(char *)
		     malloc((opcode_size+srcopr_size+destopr_size))) == NULL)
  {
	/* unsuccessful -> free node and abort! */
	free(cnode);
	return(NULL);
  }
  	
  /* set src and dest operand pointers */
  cnode->srcopr = cnode->opcode + opcode_size; 	
  cnode->destopr = cnode->srcopr + srcopr_size;
	
  /* return a pointer to the CODE node! */
  return(cnode);
}

void free_code(cnode)
CODE *cnode;
{
/* 
** Frees all the memory associated with
** a CODE node, including its members.
*/

  if (cnode)
  {
	if (cnode->opcode) free(cnode->opcode);
	free(cnode);
  }
}

BOOL  alloc_code_members(cnode,opcode,srcopr,destopr)
CODE  *cnode;
char  *opcode,*srcopr,*destopr;
{
/*
** Allocate memory for a CODE node's
** opcode, srcopr and destopr fields.
**
** If the allocation fails, a boolean 
** FALSE value is returned.
*/
ULONG opcode_size,srcopr_size,destopr_size;

  /* is the CODE node non-NULL? */
  if (cnode == NULL) return(FALSE);

  /* allocate opcode,srcopr,destopr */
  opcode_size  = strlen(opcode)+1;
  srcopr_size  = strlen(srcopr)+1;
  destopr_size = strlen(destopr)+1;

  if ((cnode->opcode=(char *)
		     malloc((opcode_size+srcopr_size+destopr_size))) == NULL)
  return(FALSE);
  	
  /* set src and dest operand pointers */
  cnode->srcopr = cnode->opcode + opcode_size; 	
  cnode->destopr = cnode->srcopr + srcopr_size;
 	
  /* we got this far so return TRUE to indicate success! */
  return(TRUE);
}

void free_code_members(cnode)
CODE *cnode;
{
/* 
** Frees all the memory associated with
** a CODE node's members.
*/

  if (cnode)
  {
	if (cnode->opcode) free(cnode->opcode);
	cnode->opcode  = NULL;
	cnode->srcopr  = NULL;
	cnode->destopr = NULL;
  }
}
