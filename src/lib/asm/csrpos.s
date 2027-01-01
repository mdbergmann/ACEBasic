;
; csrpos.s -- an ACE linked library module: CSRLIN and POS.
; Copyright (C) 1998 David Benn
; 
; Licensed under the Apache License, Version 2.0 (the "License");
; you may not use this file except in compliance with the License.
; You may obtain a copy of the License at
;
;     http://www.apache.org/licenses/LICENSE-2.0
;
; Unless required by applicable law or agreed to in writing, software
; distributed under the License is distributed on an "AS IS" BASIS,
; WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
; See the License for the specific language governing permissions and
; limitations under the License.
;
; Originally released by David Benn under the GNU General Public License
; (version 2 or later). Relicensed under the Apache License 2.0 with the
; permission of David Benn. See the NOTICE file.
;
; Author: David J Benn
;   Date: 19th March 1994
;
; registers d0-d6 and a0-a3 are modified by some of the following. BEWARE!
;
; a4,a5 are used by link/unlk.
; a6 is library base holder.
; a7 is stack pointer. 
; d7 is used for array index calculations.
;

; * CONSTANTS *

cp_x		equ	36
cp_y		equ	38
Font		equ	52
tf_YSize	equ	20
tf_XSize	equ	24
	
	; functions
	xdef	_pos
	xdef	_csrlin
	
   	; external references
	xref	_IntuiMode
	xref	_RPort

	SECTION csrpos_code,CODE

;
; POS - returns the cursor's column for the current screen.
;
_pos:
	cmpi.b	#1,_IntuiMode
	beq.s	_dopos

	; in a window, so return zero
	moveq	#0,d0
	rts
	
_dopos:
	movea.l	_RPort,a0
	move.w	cp_x(a0),d0
	ext.l	d0
	movea.l	Font(a0),a0
	move.w	tf_XSize(a0),d1
	divu	d1,d0
	addq	#1,d0	; COLUMN = x/font width + 1			
	rts			

;
; CSRLIN - returns the cursor's line for the current screen.
;
_csrlin:
	cmpi.b	#1,_IntuiMode
	beq.s	_docsrlin

	; in a window, so return zero
	moveq	#0,d0
	rts

_docsrlin:
	movea.l	_RPort,a0
	move.w	cp_y(a0),d0
	ext.l	d0
	movea.l	Font(a0),a0
	move.w	tf_YSize(a0),d1
	addq	#2,d0
	divu	d1,d0	; LINE = (y+2)/font height
	rts

	END
